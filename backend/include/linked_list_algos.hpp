#ifndef LINKED_LIST_ALGOS_HPP
#define LINKED_LIST_ALGOS_HPP

#include <string>
#include "dynamic_array.hpp"
#include "json.hpp"
#include "trace.hpp"

// Module 3: Linked List Algorithms implemented using raw pointer nodes
namespace LinkedListAlgorithms {
    JsonValue reverseList(const DynamicArray<int>& values);
    JsonValue floydCycleDetection(const DynamicArray<int>& values, int cycleIndex);
    JsonValue mergeTwoSorted(const DynamicArray<int>& listA, const DynamicArray<int>& listB);
    JsonValue findIntersection(const DynamicArray<int>& prefixA,
                               const DynamicArray<int>& prefixB,
                               const DynamicArray<int>& sharedTail);
    JsonValue addTwoNumbers(const DynamicArray<int>& digitsA, const DynamicArray<int>& digitsB);
    JsonValue flattenMultilevel(const std::string& spec);
}

#endif // LINKED_LIST_ALGOS_HPP
