# Project 18 — Balanced-Tree Employee and Record Management Index

A complete **Advanced Data Structures** academic project implemented with **manual C++17 data structures**, **CMake**, a **lightweight HTTP/JSON REST backend**, and a clean **HTML5 / CSS3 / Vanilla JavaScript** dashboard.

---

## 1. Problem Statement & Objectives

Ordinary unbalanced Binary Search Trees degrade to **O(N)** linked lists when employee IDs arrive in sorted or reverse-sorted order. **Project 18** builds an algorithm-focused Employee Index that:
1. Implements **AVL Trees** and **Red-Black Trees** completely manually using C++ classes and raw pointers.
2. Synchronizes every employee record across **AVL Tree**, **Red-Black Tree**, **Unbalanced BST (baseline)**, **Custom Hash Table (Separate Chaining)**, **FIFO Batch Queue**, and **Update History Linked List**.
3. Visualizes actual C++ node states, heights, balance factors, node colors, search paths, rotations, and recolorings step by step.
4. Measures real performance using C++ `std::chrono::steady_clock` across random, sorted, reverse-sorted, duplicate-heavy, and mixed workloads (up to 50,000 records).

---

## 2. Strict STL Compliance

No STL containers replace assessed data structures:
- ❌ No `std::map` or `std::set` (replaced by custom `AVLTree` and `RedBlackTree`).
- ❌ No `std::unordered_map` (replaced by custom `HashTable` with separate chaining).
- ❌ No `std::queue` or `std::list` (replaced by custom pointer-based `OperationQueue` and `HistoryLinkedList`).
- ✅ `std::vector`, `std::string`, `<chrono>`, `<mutex>`, and `<thread>` are used strictly for exchange payloads, timing, and server infrastructure.

---

## 3. Folder Structure

```text
Employee-Management-ADS/
├── backend/
│   ├── CMakeLists.txt
│   ├── include/
│   │   ├── Employee.h
│   │   ├── TraceEvent.h
│   │   ├── Json.h              # Self-contained JSON exchange header
│   │   ├── HttpServer.h        # Self-contained HTTP/1.1 REST server header
│   │   ├── AVLTree.h
│   │   ├── RedBlackTree.h
│   │   ├── HashTable.h
│   │   ├── BST.h
│   │   ├── Queue.h
│   │   ├── LinkedList.h
│   │   ├── EmployeeManager.h
│   │   └── ApiServer.h
│   ├── src/
│   │   ├── main.cpp
│   │   ├── AVLTree.cpp
│   │   ├── RedBlackTree.cpp
│   │   ├── HashTable.cpp
│   │   ├── BST.cpp
│   │   ├── Queue.cpp
│   │   ├── LinkedList.cpp
│   │   ├── EmployeeManager.cpp
│   │   └── ApiServer.cpp
│   └── tests/
│       └── test_trees.cpp
├── frontend/
│   ├── index.html
│   ├── css/style.css
│   └── js/
│       ├── api.js
│       ├── visualization.js
│       ├── employee.js
│       ├── avl.js
│       ├── redblack.js
│       ├── comparison.js
│       ├── benchmark.js
│       └── app.js
└── README.md
```

---

## 4. Complexity Summary

| Data Structure | Search | Insert | Delete | Range Query | Aux. Space |
|---|---|---|---|---|---|
| **AVL Tree** | O(log N) | O(log N) | O(log N) | O(log N + K) | O(N) |
| **Red-Black Tree** | O(log N) | O(log N) | O(log N) | O(log N + K) | O(N) |
| **BST (Baseline)** | O(N) worst | O(N) worst | O(N) worst | O(N) worst | O(N) |
| **Hash Table (Chaining)** | O(1) avg / O(N) worst | O(1) avg | O(1) avg | O(N) | O(N + M) |
| **FIFO Queue (Linked)** | — | Enqueue O(1) | Dequeue O(1) | — | O(N) |
| **History Linked List** | O(N) | Prepend O(1) | — | — | O(N) |

---

## 5. Build & Run Instructions (Windows)

This project ships with self-contained header-only `HttpServer.h` and `Json.h` — **zero manual library downloads required** to build offline!

### Option A: Build with CMake (Recommended)
Open a terminal inside `Employee-Management-ADS/backend/`:

```powershell
# Using Visual Studio / Ninja / MinGW generator installed on your system:
cmake -S . -B build
cmake --build build --config Release

# Run the standalone unit tests first:
.\build\test_trees.exe

# Run the backend server (serves BOTH API and frontend):
.\build\employee_ads_server.exe
```

If using MSYS2 MinGW without Ninja in PATH, specify the generator explicitly:
```powershell
cmake -S . -B build -G "MSYS Makefiles"
cmake --build build
```

### Option B: Direct `g++` Build (Zero Make/Ninja Required)
```powershell
cd Employee-Management-ADS/backend

# Build & run unit tests
g++ -std=c++17 -O2 -Iinclude src/AVLTree.cpp src/RedBlackTree.cpp src/HashTable.cpp src/BST.cpp src/Queue.cpp src/LinkedList.cpp tests/test_trees.cpp -o test_trees.exe
.\test_trees.exe

# Build & run HTTP server
g++ -std=c++17 -O2 -Iinclude src/main.cpp src/AVLTree.cpp src/RedBlackTree.cpp src/HashTable.cpp src/BST.cpp src/Queue.cpp src/LinkedList.cpp src/EmployeeManager.cpp src/ApiServer.cpp -lws2_32 -pthread -o employee_ads_server.exe
.\employee_ads_server.exe
```

### Open the Web Dashboard
Open your browser and visit:
```
http://localhost:8080
```
*(You may also open `frontend/index.html` using VS Code Live Server — CORS is enabled automatically.)*

### Optional: Configuring `cpp-httplib` & `nlohmann/json` via CMake
If your course requires external third-party headers via CMake `FetchContent`:
```cmake
include(FetchContent)
FetchContent_Declare(httplib GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git GIT_TAG v0.18.3)
FetchContent_Declare(nlohmann_json GIT_REPOSITORY https://github.com/nlohmann/json.git GIT_TAG v3.11.3)
FetchContent_MakeAvailable(httplib nlohmann_json)
```

---

## 6. REST API Endpoints

| Method | Endpoint | Purpose |
|---|---|---|
| `GET` | `/api/health` | Backend status check |
| `GET` | `/api/employees?order=asc&department=` | Ordered employee report |
| `POST` | `/api/employees` | Add employee across all indexes |
| `GET` | `/api/employees/:id` | 3-way search (AVL, RBT, Hash) with comparisons & paths |
| `PUT` | `/api/employees/:id` | Update employee (handles ID changes safely) |
| `DELETE` | `/api/employees/:id` | Delete employee from all indexes with fixup trace |
| `GET` | `/api/avl` / `POST /api/avl/preset` | AVL state + LL/RR/LR/RL demos |
| `GET` | `/api/redblack` / `POST /api/redblack/preset` | Red-Black state + Case 1/2/3 & Delete Fixup demos |
| `GET` | `/api/bst` | Unbalanced BST state & traversals |
| `GET` | `/api/hash` | Hash table buckets, collisions & load factor |
| `GET` | `/api/range?min=104&max=118` | Inorder-pruned range query |
| `GET` | `/api/departments` | Department-wise aggregated summary |
| `GET` / `POST` | `/api/batch` | Custom FIFO Queue enqueue, process & clear |
| `GET` | `/api/history` | Update history linked list |
| `GET` | `/api/metrics` | Live comparison metrics |
| `POST` | `/api/benchmark` | C++ `std::chrono` benchmark (100–50,000 records) |
| `GET` | `/api/validate` | Live invariant & cross-index consistency validation |
| `GET` | `/api/tests` | Runs all 14 automated C++ edge-case tests |
| `POST` | `/api/reset` | Resets to 12 deterministic sample employees |

---

## 7. Viva & Live Classroom Demonstration Guide

1. **Home Dashboard**: Point out live synchronized counts, height comparison, and passing invariant badge.
2. **AVL Visualizer**: Click `Demo LL`, `Demo RR`, `Demo LR`, and `Demo RL`. Use **Pause / Next Step / Auto Play** to explain balance factors and rotations.
3. **Red-Black Visualizer**: Click `Case 1: Red Uncle`, `Case 2+3: Triangle`, and `Delete Fixup` to explain recoloring vs rotations and constant black-height.
4. **Employee Management**: Add a duplicate ID (rejected!), search an existing ID (compare Hash vs AVL vs RBT comparisons!), run Range Query `[104, 118]`, and edit an employee ID (old deleted & new reinserted!).
5. **Batch Operations**: Click `Load 4-Step Demo Batch`, inspect `FRONT` and `REAR`, then click `Process Batch (FIFO)`.
6. **Performance Benchmarking**: Run **5,000 Sorted Employee IDs** to show AVL/RBT staying at height ~13–17 while the unbalanced BST spikes dramatically.
7. **Testing & Validation**: Click `Run All 14 Automated Tests` to display live `Passed` checks for every required edge case.
