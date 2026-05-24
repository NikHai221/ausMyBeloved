#include <libds/mm/system_memory_manager.hpp>
#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include "data_frame.hpp"
#include "csv_loader.hpp"
#include <libds/amt/explicit_hierarchy.hpp>
#include <libds/amt/implicit_sequence.hpp>
#include <libds/adt/table.hpp> 

// ==========================================
// OPERÁTORY PRE ŠTRUKTÚRU IP
// Umožňujú správne matematické porovnávanie
// v štruktúre Treap (binárny vyhľadávací strom).
// ==========================================

inline bool operator==(const IP& a, const IP& b) {
    return a.ip[0] == b.ip[0] && a.ip[1] == b.ip[1] && 
           a.ip[2] == b.ip[2] && a.ip[3] == b.ip[3];
}

inline bool operator<(const IP& a, const IP& b) {
    for (int i = 0; i < 4; ++i) {
        if (a.ip[i] < b.ip[i]) return true;
        if (a.ip[i] > b.ip[i]) return false;
    }
    return false; // Sú úplne zhodné
}

inline bool operator>(const IP& a, const IP& b) {
    return b < a;
}

inline bool operator!=(const IP& a, const IP& b) {
    return !(a == b);
}

// ==========================================
// OPERÁTORY PRE IMPLICIT SEQUENCE (OPRAVA KOMPILÁCIE)
// Knižnica libds ich vyžaduje na kompiláciu tabuľky.
// ==========================================

inline bool operator==(const ds::amt::ImplicitSequence<FlowRecord*>& a, const ds::amt::ImplicitSequence<FlowRecord*>& b) {
    if (a.size() != b.size()) return false;
    return &a == &b; 
}

inline bool operator!=(const ds::amt::ImplicitSequence<FlowRecord*>& a, const ds::amt::ImplicitSequence<FlowRecord*>& b) {
    return !(a == b);
}

// ==========================================
// ŠTRUKTÚRY PRE HIERARCHIU IP ADRIES
// ==========================================

struct IPNodeData {
    int hodnotaOktetu = -1; 
    ds::amt::ImplicitSequence<FlowRecord*> zaznamy; 
    
    bool operator==(const IPNodeData& ine) const {
        return hodnotaOktetu == ine.hodnotaOktetu;
    }
};

using IPHierarchy = ds::amt::MultiWayExplicitHierarchy<IPNodeData>;
using NodeBlock = IPHierarchy::BlockType;

inline IPHierarchy vybudujIPHierarchiu(std::vector<FlowRecord>& suroveData) {
    IPHierarchy strom;
    NodeBlock& koren = strom.emplaceRoot();
    koren.data.hodnotaOktetu = -1; 
    
    for (FlowRecord& zaznam : suroveData) {
        NodeBlock* aktualny = &koren;
        for (int i = 0; i < 4; ++i) {
            int hladanyOktet = zaznam.src_ip.ip[i];
            NodeBlock* dalsiUzol = nullptr;
            size_t pocetSynov = strom.degree(*aktualny);
            
            for (size_t j = 0; j < pocetSynov; ++j) {
                NodeBlock* syn = strom.accessSon(*aktualny, j);
                if (syn != nullptr && syn->data.hodnotaOktetu == hladanyOktet) {
                    dalsiUzol = syn;
                    break;
                }
            }
            
            if (dalsiUzol == nullptr) {
                dalsiUzol = &strom.emplaceSon(*aktualny, pocetSynov);
                dalsiUzol->data.hodnotaOktetu = hladanyOktet;
            }
            aktualny = dalsiUzol;
        }
        aktualny->data.zaznamy.emplaceLast().data = &zaznam;
    }
    return strom;
}

class NavigatorHierarchie {
private:
    IPHierarchy* m_strom;
    NodeBlock* m_aktualny;

public:
    NavigatorHierarchie(IPHierarchy& strom) : m_strom(&strom), m_aktualny(strom.accessRoot()) {}

    NodeBlock* aktualny() const { return m_aktualny; }

    bool mozeIstVyssie() const {
        return m_aktualny != nullptr && m_strom->accessParent(*m_aktualny) != nullptr;
    }

    bool chodVyssie() {
        if (mozeIstVyssie()) {
            m_aktualny = m_strom->accessParent(*m_aktualny);
            return true;
        }
        return false;
    }

    size_t pocetSynov() const {
        if (m_aktualny == nullptr) return 0;
        return m_strom->degree(*m_aktualny);
    }

    size_t uroven() const {
        if (m_aktualny == nullptr) return 0;
        return m_strom->level(*m_aktualny);
    }

    bool prediNaOktet(int hladanyOktet) {
        if (m_aktualny == nullptr) return false;
        size_t pocet = pocetSynov();
        for (size_t i = 0; i < pocet; ++i) {
            NodeBlock* syn = m_strom->accessSon(*m_aktualny, i);
            if (syn != nullptr && syn->data.hodnotaOktetu == hladanyOktet) {
                m_aktualny = syn;
                return true;
            }
        }
        return false; 
    }
};

// ==========================================
// PREDIKÁTY A POMOCNÉ FUNKCIE PRE FILTRE
// ==========================================

bool predikatyVzdyPravda(const FlowRecord&) {
    return true;
}

void vypisZaznam(FlowRecord& r) {
    r.print();
}

template <typename Kolekcia>
auto vlozDoKolekcie(Kolekcia& vystup) {
    return [&](FlowRecord& r) { vystup.push_back(r); };
}

void vypisFiltrovane(DataFrame<FlowRecord>& filtrovane, UniProc& nastroj) {
    nastroj.execute(filtrovane.begin(), filtrovane.end(), predikatyVzdyPravda, vypisZaznam);
}

bool zhodaSMaskou(const IP& adresa, const IP& ciel, int maska) {
    if (maska <= 0) return true;
    if (maska > 32) maska = 32;
    int celeOktety = maska / 8;
    int zvysneBity = maska % 8;

    for (int i = 0; i < celeOktety; ++i) {
        if (adresa.ip[i] != ciel.ip[i]) return false;
    }
    if (zvysneBity > 0 && celeOktety < 4) {
        unsigned char bitovaMaska = 0xFF << (8 - zvysneBity);
        return (adresa.ip[celeOktety] & bitovaMaska) == (ciel.ip[celeOktety] & bitovaMaska);
    }
    return true;
}

void zozbierajZaznamy(IPHierarchy& strom, NodeBlock* uzol, DataFrame<FlowRecord>& vystup) {
    if (!uzol) return;
    
    if (strom.level(*uzol) == 4) {
        for (FlowRecord* ptr : uzol->data.zaznamy) {
            if (ptr != nullptr) {
                vystup.push_back(*ptr);
            }
        }
        return;
    }
    
    size_t pocetSynov = strom.degree(*uzol);
    for (size_t i = 0; i < pocetSynov; ++i) {
        NodeBlock* syn = strom.accessSon(*uzol, i);
        if (syn) zozbierajZaznamy(strom, syn, vystup);
    }
}

// ==========================================
// FUNKCIE PRE KONZOLOVÝ VSTUP
// ==========================================

bool nacitajCislo(const std::string& vyzva, int& hodnota) {
    while (true) {
        std::cout << vyzva;
        std::string riadok;
        if (!std::getline(std::cin, riadok)) return false;
        std::istringstream stream(riadok);
        if ((stream >> hodnota) && (stream >> std::ws).eof()) return true;
        std::cout << "Neplatna hodnota! \n";
    }
}

bool nacitajDlhsiRozsah(const std::string& vyzva, long& minHodnota, long& maxHodnota) {
    while (true) {
        std::cout << vyzva;
        std::string riadok;
        if (!std::getline(std::cin, riadok)) return false;
        for (char& c : riadok) { if (c == ',' || c == ';' || c == '-') c = ' '; }
        std::istringstream stream(riadok);
        if ((stream >> minHodnota >> maxHodnota) && (stream >> std::ws).eof()) {
            if (minHodnota > maxHodnota) std::swap(minHodnota, maxHodnota);
            return true;
        }
        std::cout << "Neplatny rozsah (skuste napr. 100 200).\n";
    }
}

bool nacitajCiselnyRozsah(const std::string& vyzva, int& minHodnota, int& maxHodnota) {
    long minL = 0, maxL = 0;
    if (!nacitajDlhsiRozsah(vyzva, minL, maxL)) return false;
    minHodnota = static_cast<int>(minL);
    maxHodnota = static_cast<int>(maxL);
    return true;
}

// ==========================================
//              HLAVNÁ FUNKCIA
// ==========================================

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cout << "Zly vstup - chyba nazov suboru\n";
        return 1;
    }
    std::vector<FlowRecord> suroveData;
    suroveData = loadCSV(argv[1]);

    if (suroveData.empty()) {
        std::cerr << "Koniec programu, zly subor alebo prazdne data.\n";
        return 1;
    }

    // Vybudovanie hierarchie (Strom)
    IPHierarchy ipStrom = vybudujIPHierarchiu(suroveData);
    NavigatorHierarchie navigator(ipStrom);
    
    // Vybudovanie tabuľky Treap
    ds::adt::Treap<IP, ds::amt::ImplicitSequence<FlowRecord*>> ipTabulka;

    for (FlowRecord& r : suroveData) {
        if (!ipTabulka.contains(r.src_ip)) {
            ipTabulka.insert(r.src_ip, ds::amt::ImplicitSequence<FlowRecord*>());
        }
        ipTabulka.find(r.src_ip).emplaceLast().data = &r;
    }

    DataFrame<FlowRecord> hlavnyDataFrame(std::move(suroveData));
    UniProc nastrojNaSpracovanie;

    bool aplikaciaBezi = true;
    while (aplikaciaBezi) { 
        std::cout << "\n=============================================\n";
        std::cout << "--- HLAVNE MENU ---\n";
        std::cout << "[Hierarchia] Aktualna hlbka (0 = koren, 4 = list): " << navigator.uroven() << "\n";
        
        if (navigator.uroven() < 4) {
            size_t pocet = navigator.pocetSynov();
            if (pocet > 0) {
                std::cout << "Dostupne vetvy (oktety): ";
                for (size_t i = 0; i < pocet; ++i) {
                    NodeBlock* syn = ipStrom.accessSon(*navigator.aktualny(), i);
                    if (syn) std::cout << syn->data.hodnotaOktetu << " ";
                }
                std::cout << "\n";
            } else {
                std::cout << "Ziadne podradene oktety.\n";
            }
        } else {
            std::cout << "Ste na konci (vsetky oktety IP adresy su zadane).\n";
        }

        std::cout << "\nAKCIE:\n";
        std::cout << " 1. Prejst hlbsie do podvetvy (vybrat oktet)\n";
        std::cout << " 2. Ist o uroven vyssie (krok spat)\n";
        std::cout << " 3. Spustit Filter 1: podla cielovej IP a portov (nad aktualnym podstromom)\n";
        std::cout << " 4. Spustit Filter 2: podla prenesenych bytov (nad aktualnym podstromom)\n";
        std::cout << " 5. Vypisat vsetky zaznamy v aktualnom podstrome\n";
        std::cout << " 6. Rychle vyhladavanie cez tabulku (zadajte presnu zdrojovu IP)\n";
        std::cout << " 7. Ukoncit program\n";
        std::cout << "Vasa volba: ";
        
        std::string vstupMenu;
        if (!std::getline(std::cin, vstupMenu)) break;

        int volba;
        std::istringstream stream(vstupMenu);
        if (!(stream >> volba)) {
            std::cout << "Neplatny vstup. Zadajte cislo (1-7).\n";
            continue;
        }

        // --- Navigácia ---
        if (volba == 1) {
            if (navigator.uroven() >= 4) {
                std::cout << "-> Ste na konci (v liste), neda sa ist hlbsie.\n";
            } else {
                int zadanyOktet;
                if (nacitajCislo("Zadajte hodnotu oktetu, na ktory chcete prejst: ", zadanyOktet)) {
                    if (navigator.prediNaOktet(zadanyOktet)) {
                        std::cout << "-> Uspesne ste presli na oktet " << zadanyOktet << ".\n";
                    } else {
                        std::cout << "-> Chyba: Oktet " << zadanyOktet << " sa v tejto vetve nenachadza!\n";
                    }
                }
            }
        } 
        else if (volba == 2) {
            if (navigator.chodVyssie()) {
                std::cout << "-> Presunuli ste sa o uroven vyssie.\n";
            } else {
                std::cout << "-> Ste v koreni, vyssie sa neda ist.\n";
            }
        } 
        
        // --- Filtre (Inteligentne aplikované buď na všetko, alebo na podstrom) ---
        else if (volba >= 3 && volba <= 5) {
            DataFrame<FlowRecord>* dataNaFiltrovanie;
            DataFrame<FlowRecord> zozbieraneData({}); // Lokálna kópia ak sme v podstrome

            // Optimalizácia: ak sme v koreni, použijeme rovno hlavný DataFrame so všetkými dátami
            if (navigator.uroven() == 0) {
                dataNaFiltrovanie = &hlavnyDataFrame;
                std::cout << "\n-> Aplikujem filter na cely subor (" << dataNaFiltrovanie->size() << " zaznamov).\n";
            } else {
                zozbierajZaznamy(ipStrom, navigator.aktualny(), zozbieraneData);
                dataNaFiltrovanie = &zozbieraneData;
                std::cout << "\n-> Aplikujem filter na aktualny podstrom (" << dataNaFiltrovanie->size() << " zaznamov).\n";
            }

            if (dataNaFiltrovanie->size() == 0) {
                std::cout << "Ziadne data na spracovanie.\n";
                continue;
            }

            if (volba == 3) {
                std::string ipText; int maska, portMin, portMax;
                std::cout << "Cielova IP (DST IP): ";
                if (!std::getline(std::cin, ipText) || ipText.empty()) continue;
                if (!nacitajCislo("Maska (0-32): ", maska)) continue;
                if (!nacitajCiselnyRozsah("Porty (min max): ", portMin, portMax)) continue;

                DataFrame<FlowRecord> filtrovane({});
                IP ciel = createIP(ipText);
                auto predikatUtok = [&](const FlowRecord& r) { return zhodaSMaskou(r.dst_ip, ciel, maska) && (r.dst_port >= portMin && r.dst_port <= portMax); };
                nastrojNaSpracovanie.execute(dataNaFiltrovanie->begin(), dataNaFiltrovanie->end(), predikatUtok, vlozDoKolekcie(filtrovane));
                std::cout << "\nVYSLEDOK FILTRA:\n";
                vypisFiltrovane(filtrovane, nastrojNaSpracovanie);
            } 
            else if (volba == 4) {
                long bajtyMin, bajtyMax;
                if (!nacitajDlhsiRozsah("Rozsah bytov (min max): ", bajtyMin, bajtyMax)) continue;

                DataFrame<FlowRecord> filtrovane({});
                auto predikatVelkost = [&](const FlowRecord& r) { return r.bytes >= bajtyMin && r.bytes <= bajtyMax; };
                nastrojNaSpracovanie.execute(dataNaFiltrovanie->begin(), dataNaFiltrovanie->end(), predikatVelkost, vlozDoKolekcie(filtrovane));
                std::cout << "\nVYSLEDOK FILTRA:\n";
                vypisFiltrovane(filtrovane, nastrojNaSpracovanie);
            } 
            else if (volba == 5) {
                std::cout << "\nVSETKY ZAZNAMY:\n";
                nastrojNaSpracovanie.execute(dataNaFiltrovanie->begin(), dataNaFiltrovanie->end(), predikatyVzdyPravda, vypisZaznam);
            }
        } 
        
        // --- Tabuľka ---
        else if (volba == 6) {
            std::cout << "\n--- VYHLADAVANIE CEZ TABULKU (SRC IP) ---\n";
            std::cout << "Zadajte zdrojovu IP adresu (napr. 147.32.84.165): ";
            std::string hladanaIpText;
            
            if (std::getline(std::cin, hladanaIpText) && !hladanaIpText.empty()) {
                IP hladanaIp = createIP(hladanaIpText);

                if (ipTabulka.contains(hladanaIp)) {
                    auto& najdeneZaznamy = ipTabulka.find(hladanaIp);
                    
                    std::cout << "\n-> Najdenych " << najdeneZaznamy.size() << " zaznamov pre IP " << hladanaIpText << ":\n";
                    for (FlowRecord* ptr : najdeneZaznamy) {
                        if (ptr != nullptr) {
                            ptr->print();
                        }
                    }
                } else {
                    std::cout << "\n-> Informacia: Ziadne zaznamy pre IP adresu " << hladanaIpText << " neexistuju.\n";
                }
            }
        } 
        
        // --- Koniec ---
        else if (volba == 7) {
            aplikaciaBezi = false;
            std::cout << "Ukoncujem aplikaciu.\n";
        } 
        else {
            std::cout << "Neznama volba v menu. Skuste to znova.\n";
        }
    }
    
    return 0;
}