#include <algorithm>
#include <cassert>
#include <iostream>
#include <random>
#include <vector>
#include "../include/AVLTree.h"
#include "../include/BST.h"
#include "../include/HashTable.h"
#include "../include/LinkedList.h"
#include "../include/Queue.h"
#include "../include/RedBlackTree.h"

using namespace ads;

static Employee makeEmp(int id) {
    return Employee(id, "Employee " + std::to_string(id), "Engineering", "Developer", 75000 + id * 100, 30, 5.0);
}

static int passed = 0;
static int failed = 0;

static void check(bool cond, const std::string& name) {
    if (cond) {
        std::cout << "[PASS] " << name << "\n";
        ++passed;
    } else {
        std::cerr << "[FAIL] " << name << "\n";
        ++failed;
    }
}

int main() {
    std::cout << "=== Project 18 Independent Data Structure Unit Tests ===\n";

    // 1. Empty trees
    {
        AVLTree avl;
        RedBlackTree rbt;
        check(avl.size() == 0 && avl.validate().valid, "Empty AVL valid");
        check(rbt.size() == 0 && rbt.validate().valid, "Empty Red-Black valid");
        check(avl.search(99) == nullptr && rbt.search(99) == nullptr, "Search missing in empty trees");
    }

    // 2. Single employee + delete
    {
        AVLTree avl;
        RedBlackTree rbt;
        avl.insert(makeEmp(50));
        rbt.insert(makeEmp(50));
        check(avl.size() == 1 && avl.validate().valid, "Single node AVL valid");
        check(rbt.size() == 1 && rbt.validate().valid, "Single node RBT valid");
        check(!avl.insert(makeEmp(50)), "AVL rejects duplicate ID");
        check(!rbt.insert(makeEmp(50)), "RBT rejects duplicate ID");
        check(avl.remove(50) && avl.size() == 0 && avl.validate().valid, "AVL delete sole root");
        check(rbt.remove(50) && rbt.size() == 0 && rbt.validate().valid, "RBT delete sole root");
    }

    // 3. AVL all 4 rotation cases
    {
        AVLTree ll; ll.insert(makeEmp(30)); ll.insert(makeEmp(20)); ll.insert(makeEmp(10));
        check(ll.height() == 2 && ll.totalRotations() == 1 && ll.validate().valid, "AVL LL rotation");

        AVLTree rr; rr.insert(makeEmp(10)); rr.insert(makeEmp(20)); rr.insert(makeEmp(30));
        check(rr.height() == 2 && rr.totalRotations() == 1 && rr.validate().valid, "AVL RR rotation");

        AVLTree lr; lr.insert(makeEmp(30)); lr.insert(makeEmp(10)); lr.insert(makeEmp(20));
        check(lr.height() == 2 && lr.totalRotations() == 2 && lr.validate().valid, "AVL LR rotation");

        AVLTree rl; rl.insert(makeEmp(10)); rl.insert(makeEmp(30)); rl.insert(makeEmp(20));
        check(rl.height() == 2 && rl.totalRotations() == 2 && rl.validate().valid, "AVL RL rotation");
    }

    // 3a. Real algorithm events contain replayable intermediate tree snapshots.
    {
        AVLTree avl;
        avl.insert(makeEmp(30));
        avl.insert(makeEmp(20));
        OperationMetrics avlTrace;
        avl.insert(makeEmp(10), &avlTrace, true);
        bool avlRotationSnapshot = false;
        bool avlFinalSnapshot = false;
        for (const auto& event : avlTrace.events) {
            if (event.action == "ROTATE_RIGHT" && event.snapshotScope == "subtree" &&
                event.snapshotTarget == 30 && event.snapshot.getInt("key") == 20) {
                avlRotationSnapshot = true;
            }
            if (event.action == "FINAL" && event.snapshot.getInt("key") == 20) avlFinalSnapshot = true;
        }
        check(avlRotationSnapshot && avlFinalSnapshot && avl.validate().valid,
              "AVL rotation trace captures intermediate and final C++ snapshots");

        RedBlackTree rbt;
        rbt.insert(makeEmp(30));
        rbt.insert(makeEmp(10));
        OperationMetrics rbtTrace;
        rbt.insert(makeEmp(20), &rbtTrace, true);
        bool rotationSnapshot = false, validationEvent = false;
        for (const auto& event : rbtTrace.events) {
            if ((event.action == "ROTATE_LEFT" || event.action == "ROTATE_RIGHT") && !event.snapshot.isNull()) {
                rotationSnapshot = true;
            }
            if (event.action == "VALIDATE" && event.snapshot.getInt("key") == 20) validationEvent = true;
        }
        check(rotationSnapshot && validationEvent && rbt.validate().valid,
              "Red-Black fix-up trace captures rotation and validation snapshots");
    }

    // 4. Increasing & decreasing sequences (500 nodes)
    {
        AVLTree avl;
        RedBlackTree rbt;
        for (int i = 1; i <= 500; ++i) {
            avl.insert(makeEmp(i));
            rbt.insert(makeEmp(i));
        }
        check(avl.size() == 500 && avl.validate().valid && avl.height() <= 10, "AVL sorted 500 nodes balanced");
        check(rbt.size() == 500 && rbt.validate().valid && rbt.height() <= 18, "RBT sorted 500 nodes balanced");

        AVLTree avlDec;
        RedBlackTree rbtDec;
        for (int i = 500; i >= 1; --i) {
            avlDec.insert(makeEmp(i));
            rbtDec.insert(makeEmp(i));
        }
        check(avlDec.validate().valid && rbtDec.validate().valid, "Reverse-sorted 500 nodes valid");
    }

    // 5. Random stress test: insert 2000, range query, delete 1000, validate every step
    {
        std::vector<int> ids;
        for (int i = 1; i <= 2000; ++i) ids.push_back(i * 3);
        std::mt19937 rng(42);
        std::shuffle(ids.begin(), ids.end(), rng);

        AVLTree avl;
        RedBlackTree rbt;
        HashTable ht(257);
        for (int id : ids) {
            Employee e = makeEmp(id);
            avl.insert(e);
            rbt.insert(e);
            ht.insert(e);
        }
        check(avl.validate().valid && rbt.validate().valid, "Random 2000 insert valid");

        auto range = avl.rangeQuery(300, 600);
        check(range.size() == 101 && range.front().id == 300 && range.back().id == 600, "Inorder range query exact");

        bool delOk = true;
        for (int i = 0; i < 1000; ++i) {
            int id = ids[i];
            if (!avl.remove(id) || !rbt.remove(id) || !ht.remove(id)) delOk = false;
        }
        check(delOk && avl.size() == 1000 && rbt.size() == 1000 && ht.size() == 1000, "Consistent delete of 1000 nodes");
        check(avl.validate().valid && rbt.validate().valid, "AVL & RBT remain valid after 1000 deletes");
        check(!avl.remove(999999) && !rbt.remove(999999) && !ht.remove(999999), "Reject deleting non-existing ID");
    }

    // 6. Queue FIFO & History Linked List
    {
        OperationQueue q;
        BatchOperation a{1, "INSERT", 10, makeEmp(10)};
        BatchOperation b{2, "DELETE", 10, Employee{}};
        q.enqueue(a);
        q.enqueue(b);
        BatchOperation out;
        check(q.dequeue(out) && out.opId == 1, "Queue FIFO dequeue 1");
        check(q.dequeue(out) && out.opId == 2 && q.isEmpty(), "Queue FIFO dequeue 2");

        HistoryLinkedList ll;
        ll.addRecord({"2026-01-01", "INSERT", 10, "Added #10", "", "ID 10"});
        ll.addRecord({"2026-01-02", "UPDATE", 10, "Updated #10", "ID 10", "ID 10 v2"});
        auto recs = ll.traverse();
        check(recs.size() == 2 && recs[0].operation == "UPDATE", "Linked list history stores newest first");
    }

    std::cout << "\nSummary: " << passed << " passed, " << failed << " failed.\n";
    return failed == 0 ? 0 : 1;
}
