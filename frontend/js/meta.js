// Beginner-friendly algorithm explanation metadata for all 10 DSA syllabus modules.
const ALGO_META = {
  mod1_hash: {
    name: "Hash Table (Separate Chaining)",
    purpose: "Stores and retrieves employee records in near-constant time by converting Employee ID into a bucket index using hash(id) = id % 11.",
    input: "Employee ID (integer key) and employee record.",
    output: "Bucket index, collision trace, updated hash table, or matched employee record.",
    steps: "1. Compute bucket index = ID % 11.\n2. Visit bucket[index].\n3. On insert, if the bucket already has nodes, prepend to the linked list chain (collision handling).\n4. On search/delete, walk only that short chain.",
    time: "O(1) average, O(n) worst case",
    space: "O(n + m) where m = bucket count",
    application: "Database indexing, caches, symbol tables, instant Employee ID lookups.",
    beginner: "Think of 11 labeled mailboxes. Instead of checking every employee file, you divide the ID by 11 and go straight to the remainder's mailbox. If two employees share a mailbox, we simply clip their files together as a short chain."
  },
  mod1_window: {
    name: "Sliding Window Algorithm",
    purpose: "Computes the best contiguous subarray of fixed length k (e.g., peak payroll window or highest k-day metric sum) without recomputing from scratch.",
    input: "Numeric array and window size k.",
    output: "Best starting/ending indices, optimal sum, average, and per-slide trace.",
    steps: "1. Sum the first k elements.\n2. Slide window right by 1: subtract leaving element, add entering element.\n3. Update best sum whenever improved.",
    time: "O(n)",
    space: "O(1)",
    application: "Moving averages in finance, peak traffic monitoring, rolling salary analysis.",
    beginner: "Imagine looking through a cardboard cutout of width k sliding across a row of numbers. Each move drops one number on the left and picks up one on the right."
  },
  mod1_twoptr: {
    name: "Two-Pointer Technique",
    purpose: "Finds a pair of numbers that add up to a target sum in linear scan time after sorting.",
    input: "Numeric array and target sum.",
    output: "Sorted array and matching index/value pair (or not found).",
    steps: "1. Sort the array.\n2. Place left pointer at index 0 and right pointer at index n-1.\n3. If sum < target, move left++; if sum > target, move right--; else match found!",
    time: "O(n) scan (O(n log n) with sorting)",
    space: "O(1) extra scan space",
    application: "Budget pair matching, deduplication, palindrome checks, merging sorted streams.",
    beginner: "Put one finger on the smallest number and one on the biggest. If the total is too small, slide the left finger right to get a bigger number; if too big, slide the right finger left."
  },
  mod1_kadane: {
    name: "Kadane's Algorithm",
    purpose: "Finds the contiguous subarray with the maximum possible sum in a single pass.",
    input: "Array of positive and/or negative numbers (e.g., monthly profit/loss deltas).",
    output: "Maximum sum, subarray boundaries, and the best contiguous slice.",
    steps: "1. Set currentSum = maxSum = arr[0].\n2. For each next element, choose either starting fresh at arr[i] or extending currentSum + arr[i].\n3. Track the global maximum.",
    time: "O(n)",
    space: "O(1)",
    application: "Best profitable quarter streak, stock max profit analysis, signal processing.",
    beginner: "Whenever your running total drops below zero, carrying it forward only hurts future numbers—so Kadane smartly resets and starts fresh!"
  },
  mod2_list: {
    name: "Linked Lists (Singly, Doubly & Circular)",
    purpose: "Stores employees dynamically in pointer-connected nodes with flexible insertions and deletions without shifting arrays.",
    input: "Employee ID/name, operation (insert, delete, search, update, reverse), and position.",
    output: "Updated linked node chain and traversal trace.",
    steps: "1. Allocate a node with new.\n2. Update next (and prev for doubly) pointers carefully.\n3. For circular lists, tail->next always loops back to head.",
    time: "Insert/Delete at head: O(1) | Search/Position: O(n)",
    space: "O(n) nodes + pointer overhead",
    application: "Undo/redo histories, music playlists, round-robin employee shift schedulers.",
    beginner: "A linked list is like a treasure hunt: each clue card holds an employee and points to where the next clue lives."
  },
  mod3_algo: {
    name: "Classic Linked List Algorithms",
    purpose: "Demonstrates pointer manipulation mastery: reversal, Floyd's cycle detection, sorted merge, Y-intersection, digit addition, and multilevel flattening.",
    input: "Integer sequences or nested multilevel spec like 1,2[7,8[11,12],9],3,4.",
    output: "Transformed list or detection result with step-by-step pointer updates.",
    steps: "1. Build real raw-pointer nodes in C++.\n2. Run the selected pointer algorithm (prev/cur/next, tortoise/hare, dummy tail, recursion).\n3. Capture every move in the trace.",
    time: "O(n) for all 6 algorithms",
    space: "O(1) auxiliary (O(depth) for recursive flatten)",
    application: "Memory leak cycle checks, merge sort on lists, arbitrary-precision math, nested org charts.",
    beginner: "Almost every linked list puzzle becomes easy once you track 2 or 3 pointers like bookmarks while rewiring arrows carefully."
  },
  mod4_stack: {
    name: "Stacks & Expression Algorithms",
    purpose: "Follows LIFO (Last-In, First-Out) discipline using arrays, linked nodes, and O(1) min tracking—plus infix/postfix/prefix conversions and bracket validation.",
    input: "Numeric value (push/pop) or arithmetic/bracket expression.",
    output: "Updated stack state, overflow/underflow alerts, converted expression, or evaluation value.",
    steps: "1. Push inserts at top; Pop removes top.\n2. Array stack reports overflow when full; linked stack grows dynamically.\n3. Min Stack stores running minimum inside each node for O(1) getMin().",
    time: "Push / Pop / Peek / getMin: O(1) | Expressions: O(n)",
    space: "O(n)",
    application: "Function call stacks, browser back buttons, compiler expression parsing, IDE syntax checkers.",
    beginner: "Think of a stack of plates: you can only place a new plate on top and lift the top plate off."
  },
  mod5_mono: {
    name: "Monotonic Stacks & Queues",
    purpose: "Demonstrates FIFO queues (circular array & linked list), Stack-using-Queues, Queue-using-Stacks, and O(n) Next Greater/Smaller Element scans.",
    input: "Integer sequence or enqueue/dequeue operations.",
    output: "NGE/NSE array or updated queue/adapter visualization with full steps.",
    steps: "1. Circular queue wraps rear & front using modulo capacity.\n2. Monotonic stack pops elements dominated by the incoming value to resolve NGE/NSE in one pass.",
    time: "Enqueue/Dequeue: O(1) | Monotonic NGE/NSE: O(n) | Stack-via-Queues push: O(n)",
    space: "O(n)",
    application: "Task queues, print spoolers, stock span analysis, CPU scheduling.",
    beginner: "A queue is a fair checkout line (First-In, First-Out), while a monotonic stack keeps waiting items neatly sorted so the next bigger/smaller item resolves them instantly."
  },
  mod6_btree: {
    name: "Binary Tree & Traversals",
    purpose: "Represents hierarchical nodes with up to two children and explores them in Inorder, Preorder, Postorder, and Level-order.",
    input: "Key values to insert or bulk-build in level order.",
    output: "Tree diagram, height, node count, and traversal sequence.",
    steps: "1. Level-order insertion uses a custom pointer queue to fill the first open left/right spot.\n2. DFS traversals visit Root, Left, Right in different orders.\n3. BFS visits level by level.",
    time: "Traversal & Build: O(n) | Height: O(n)",
    space: "O(n)",
    application: "Org hierarchies, expression trees, file systems, decision trees.",
    beginner: "Every node is a parent with at most two branches (left and right). Different traversal orders simply change when you read the parent."
  },
  mod7_bst: {
    name: "Binary Search Tree (BST)",
    purpose: "Keeps keys ordered so left subtree < node < right subtree, enabling fast search, min/max lookup, sorted traversal, validation, and side views.",
    input: "Employee ID and operation (insert, search, delete, min, max, validate, left/right view).",
    output: "Updated BST diagram, path trace, and property check.",
    steps: "1. Compare key with current node to go left or right.\n2. Delete handles leaf, 1-child, and 2-children (inorder successor) cases.\n3. Views use BFS level boundaries.",
    time: "Average O(log n), Worst O(n) if skewed",
    space: "O(n)",
    application: "Ordered indexes, autocomplete ranges, fast numeric lookups.",
    beginner: "Like playing 'guess the number' with higher/lower hints—every step eliminates half the remaining tree when balanced!"
  },
  mod8_balanced: {
    name: "Self-Balancing Trees (AVL & Red-Black)",
    purpose: "Guarantees O(log n) height even when IDs arrive sorted, preventing BST degeneration using rotations and node coloring.",
    input: "Employee ID key to insert, delete, or search.",
    output: "Balanced tree SVG with balance factors (AVL) or RED/BLACK coloring (RBT), plus rotation log.",
    steps: "AVL: Maintain |balance factor| <= 1 using LL, RR, LR, or RL rotations.\nRed-Black: New node starts RED; fix red-red violations with recoloring and rotations while keeping root BLACK.",
    time: "Insert / Delete / Search: O(log n) guaranteed",
    space: "O(n)",
    application: "Linux kernel scheduler (RB-Tree), databases, STL std::map internals, high-speed indexes.",
    beginner: "Whenever one branch grows too tall, these trees automatically tilt and reshuffle nodes like a balanced mobile so searches never slow down."
  },
  mod9_heap: {
    name: "Binary Heaps (Min-Heap & Max-Heap)",
    purpose: "Maintains the minimum (Min-Heap) or maximum (Max-Heap) element at index 0 inside a complete binary tree backed by an array.",
    input: "Numeric value to insert/delete or array to heapify.",
    output: "Heap tree diagram, backing array, parent-child table, and sift-up/sift-down trace.",
    steps: "1. Parent of i is (i-1)/2; children are 2i+1 and 2i+2.\n2. Insert appends then sifts up.\n3. Extract swaps root with last element then sifts down.",
    time: "Insert/Extract: O(log n) | Peek: O(1) | Build Heapify: O(n)",
    space: "O(n)",
    application: "Dijkstra's shortest path, top-k leaderboards, median tracking, memory allocators.",
    beginner: "Think of a tournament bracket where every parent always beats its two children—so the champion is always right at the top!"
  },
  mod10_pq: {
    name: "Priority Queue & Heap Sort",
    purpose: "Processes employees strictly by highest priority using a Max-Heap Priority Queue, and sorts arbitrary arrays in-place step-by-step using Heap Sort.",
    input: "Employee priority tasks or unsorted integers.",
    output: "Processed highest-priority employee or step-by-step Heap Sort snapshots.",
    steps: "Priority Queue: Enqueue sifts up by priority; Dequeue serves root.\nHeap Sort: Phase 1 builds a heap; Phase 2 repeatedly swaps root into the sorted tail and sifts down.",
    time: "PQ Enqueue/Dequeue: O(log n) | Heap Sort: O(n log n) always",
    space: "Heap Sort: O(1) extra | PQ: O(n)",
    application: "HR escalation queues, OS job scheduling, hospital triage, guaranteed O(n log n) sorting.",
    beginner: "Instead of first-come first-served, a priority queue always serves the most important employee next. Heap Sort uses the same trick to pull out the largest number repeatedly until the whole list is sorted."
  }
};
