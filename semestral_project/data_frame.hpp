#ifndef DATA_FRAME_HPP
#define DATA_FRAME_HPP

#include <vector>
#include <utility>
#include <libds/adt/sorts.hpp>

template <typename T>
class DataFrame {
private:
    std::vector<T> m_data;

public:
    DataFrame(std::vector<T> data);

    auto begin();
    auto end();
    void push_back(const T& item);
    size_t size() const;
};

class UniProc {
public:
    template <typename Iterator, typename Predicate, typename Processor>
    void execute(Iterator begin, Iterator end, Predicate predicate, Processor processor);
};

template <typename T>
DataFrame<T>::DataFrame(std::vector<T> data) : m_data(std::move(data)) {}

template <typename T>
auto DataFrame<T>::begin() {
    return m_data.begin();
}

template <typename T>
auto DataFrame<T>::end() {
    return m_data.end();
}

template <typename T>
void DataFrame<T>::push_back(const T& item) {
    m_data.push_back(item);
}

template <typename T>
size_t DataFrame<T>::size() const {
    return m_data.size();
}

template <typename Iterator, typename Predicate, typename Processor>
void UniProc::execute(Iterator begin, Iterator end, Predicate predicate, Processor processor) {
    for (auto it = begin; it != end; ++it) {
        if (predicate(*it)) {
            processor(*it);
        }
    }
}

template <typename T>
class Sorter {
private:
    ds::adt::QuickSort<T> qs_algorithm;
public:
    void sort(ds::amt::ImplicitSequence<T>& seq, std::function<bool(const T&, const T&)> comparator) {
        qs_algorithm.sort(seq, comparator);
    }
};

#endif