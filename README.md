# Console-Based-Social-Media-Platform
A fully functional, console-based social media simulation built in C++ (C++11) as a Data Structures semester project. Every core feature maps directly to a classic data structure — no STL containers used for the underlying implementations.


## 📋 Table of Contents

- [Overview](#overview)
- [Data Structures Used](#data-structures-used)
- [Module Breakdown](#module-breakdown)
- [Architecture](#architecture)
- [Features](#features)
- [How to Build & Run](#how-to-build--run)
- [Menu Navigation](#menu-navigation)
- [Implementation Notes](#implementation-notes)
- [Author](#author)

---

## Overview

This project models a social media platform entirely in the console, implementing eight independent but integrated modules. Each module is backed by a specific data structure chosen to match the access patterns of that feature.

The system supports multiple users, friend networks, post feeds, stories, real-time notifications, direct messaging, and activity analytics — all managed through raw pointer-based data structures with manual memory management.

---

## Data Structures Used

| Module | Feature | Data Structure |
|---|---|---|
| A | User Directory | Hash Table with Chaining |
| B | Social Network | Undirected Graph (Adjacency List) |
| C | Posts & Feed | Doubly Linked List |
| D | Stories | Circular Linked List |
| E | Notifications | Queue (FIFO) |
| F | Analytics & Ranking | AVL Tree (Self-Balancing BST) |
| G | Messaging System | Stack per Conversation |
| H | Integration & Cleanup | Cascading Delete across all modules |

---

## Module Breakdown

### Module A — User Directory (Hash Table)

- Table size: **101 buckets** (prime for uniform distribution)
- Hash function: **Polynomial rolling hash** using Horner's method with base 31
- Collision resolution: **Chaining** via linked `User*` nodes per bucket
- Operations: `registerUser`, `loginUser`, `searchUser`, `removeFromTable`, `displayAllUsers`
- Global `currentUser` pointer tracks the active session

### Module B — Social Network (Undirected Graph)

- Each `User` node holds an **adjacency list** of `EdgeNode*` pointers
- Friendships are **bidirectional** — adding/removing an edge updates both users
- Graph traversal: **BFS** (array-based queue, no STL) and **DFS** (recursive)
- Visited tracking uses a plain `string[]` array — no `unordered_set`

### Module C — Posts & Feed (Doubly Linked List)

- Each user owns a `Post* postHead` pointing to their personal post list
- Posts are **prepended** (newest first)
- `prev` and `next` pointers enable bidirectional feed navigation (`n`/`p` keys)
- Liking a post increments its counter and syncs with the AVL tree

### Module D — Stories (Circular Linked List)

- Single `tail` pointer maintained; `tail->next` always points to the head
- New stories are inserted after the current tail, becoming the new tail
- `viewStories(cycles)` loops through the circle a configurable number of times, simulating the cyclic story viewer pattern

### Module E — Notifications (Queue)

- Standard **FIFO queue** with `front` and `rear` pointers
- Notifications are enqueued automatically by: sending a message, liking a post
- Operations: `enqueue`, `dequeue` (process oldest), `peek` (inspect front), `displayAll`

### Module F — Analytics & Ranking (AVL Tree)

Two separate AVL trees run in parallel:

| Tree | Key | Value |
|---|---|---|
| `userAVL` | `userName` | Activity count (increments on each post) |
| `postAVL` | `postID` | Like count |

- Full AVL rotations implemented: Left, Right, Left-Right, Right-Left
- `getTopK(k)` collects all nodes via in-order traversal then selection-sorts descending by value
- `rangeQuery(min, max)` prints all nodes whose value falls within the given range

### Module G — Messaging System (Stack per Conversation)

- Each `User` holds a linked list of `Conversation` objects
- Each `Conversation` holds a `Message* top` — a **LIFO stack**
- Sending a message pushes onto **both** sender's and receiver's conversation stacks simultaneously
- Operations: `sendMessage`, `viewLatestMessage` (peek), `popMessage` (pop), `displayConversation` (print full stack)

### Module H — Integration & Cascading Delete

`deleteUserAccount(userName)` performs a full teardown in order:

```
1. Remove from Hash Table
2. Remove all friendships from the Graph (both directions)
3. Delete all Posts + remove from postAVL
4. Delete all Conversations + free all Message stacks
5. Remove from userAVL
6. Clear global currentUser if it was this user
7. Free the User node itself
```

No dangling pointers or memory leaks after deletion.

---

## Architecture

```
main()
  │
  ├── HashTable        userTable       ← Module A (global)
  ├── SocialGraph      socialGraph     ← Module B (global)
  ├── PostManager      postManager     ← Module C (global)
  ├── StoryManager     storyManager    ← Module D (global)
  ├── NotificationQueue notifQueue     ← Module E (global)
  ├── AVLTree          userAVL         ← Module F (global)
  ├── AVLTree          postAVL         ← Module F (global)
  └── MessagingSystem  messagingSystem ← Module G (global)

User node (heap)
  ├── Post*          postHead    → doubly linked post list
  ├── EdgeNode*      friendHead  → adjacency list
  └── Conversation*  convHead    → list of message stacks
        └── Message* top         → LIFO message stack
```

All modules share the same `userTable` instance for user lookups, making cross-module operations (e.g. liking another user's post, messaging a friend) seamless.

---

## Features

- Register, login, logout, and delete user accounts
- Add and remove bidirectional friendships
- BFS and DFS traversal of the friend network
- Create, delete, like, and navigate posts (next/previous)
- Add and cycle through stories
- Real-time notification queue with peek and dequeue
- Direct messaging with per-conversation message stacks
- Top-K ranking of most active users and most liked posts
- Range queries on user activity and post likes
- Cross-platform timestamp support (MSVC `localtime_s` and GCC `localtime_r`)

---

## How to Build & Run

### Requirements

- C++11 or later
- MSVC (Visual Studio) **or** g++ (GCC/MinGW)

### g++ (Linux / macOS / MinGW)

```bash
g++ -std=c++11 -o social_platform main.cpp
./social_platform
```

### MSVC (Visual Studio)

```
1. Create a new Empty C++ Project
2. Add main.cpp to Source Files
3. Build → Run (Ctrl+F5)
```

No external libraries or dependencies required.

---

## Menu Navigation

```
MAIN MENU
├── 1. User Management
│     Register / Login / Logout / Delete / Search / Display All
├── 2. Social Network
│     Add Friend / Remove Friend / View Friends / BFS / DFS
├── 3. Posts & Feed
│     Create / Delete / View / Navigate (n/p) / Like
├── 4. Stories
│     Add Story / View Stories (cyclic)
├── 5. Notifications
│     View All / Peek / Process (Dequeue)
├── 6. Analytics & Ranking
│     Top-K Users / Top-K Posts / Sorted Lists / Range Queries
├── 7. Messaging System
│     Send / View Latest / Pop / View Full Conversation
└── 8. Exit
```

---

## Implementation Notes

- **No STL containers** — all lists, queues, stacks, and trees are built from scratch using raw pointers
- **No dynamic arrays** — BFS visited tracking and graph traversal use fixed-size `string[]` arrays (max 500 users)
- **Unique Post IDs** generated as `POST_001`, `POST_002`, etc. via a global counter
- **Memory management** is fully manual — every `new` has a corresponding `delete` path in Module H or the relevant manager's cleanup method
- **Cross-platform timestamps** handled via `#ifdef _MSC_VER` preprocessor guard

---

## Author

**Nehal Aftab**
Roll No: 24F-0518 · BCS-2E
FAST-NUCES CFD Campus, Faisalabad
