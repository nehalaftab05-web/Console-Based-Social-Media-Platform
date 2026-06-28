/*
 * ============================================================
 *  Console-Based Social Media Platform
 *  DATA STRUCTURES - Semester Project
 *
 *  Modules Implemented:
 *    A - User Directory       (Hash Table with Chaining)
 *    B - Social Network       (Undirected Graph)
 *    C - Posts Management     (Doubly Linked List)
 *    D - Stories              (Circular Linked List)
 *    E - Notifications        (Queue)
 *    F - Analytics & Ranking  (AVL Tree)
 *    G - Messaging System     (Stack per conversation)
 *    H - Integration / Cleanup
 *
 *  Compiler : MSVC / g++ (C++11 or later)
 *  Author   : [Your Name]
 * ============================================================
 */

#include <iostream>
#include <string>
#include <ctime>
using namespace std;

// ============================================================
//  FORWARD DECLARATIONS
// ============================================================
struct User;
struct Post;
struct Story;
struct Notification;
struct AVLNode;
struct Message;
struct Conversation;
struct EdgeNode;
struct AdjacencyNode;

// ============================================================
//  GLOBAL CURRENT USER
// ============================================================
User* currentUser = nullptr;   // Set on Login, cleared on Logout/Delete

// ============================================================
//  UTILITY - get current timestamp as string
// ============================================================
/*
 * getCurrentTimestamp()
 * Returns the current local time formatted as a readable string.
 * Used to stamp posts, messages and notifications.
 */
string getCurrentTimestamp()
{
    time_t now = time(nullptr);
    char buf[64];

    // Cross-platform safe time conversion:
    //   _MSC_VER is defined only when compiling with Microsoft Visual C++ (MSVC)
    //   localtime_s  = MSVC Windows version  (fixes C4996 warning)
    //   localtime_r  = GCC / Linux version   (thread-safe equivalent)
    struct tm timeInfo;
#ifdef _MSC_VER
    localtime_s(&timeInfo, &now);   // MSVC: args are (dest, src)
#else
    localtime_r(&now, &timeInfo);   // GCC : args are (src, dest)
#endif
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &timeInfo);

    return string(buf);
}

// ============================================================
//  MODULE C - POST NODE (declared early; User holds Post*)
// ============================================================
struct Post
{
    string postID;
    string content;
    string owner;       // userName of creator
    int    likes;
    Post* next;
    Post* prev;        // doubly linked

    Post(const string& id, const string& cnt, const string& ownerName)
        : postID(id), content(cnt), owner(ownerName),
        likes(0), next(nullptr), prev(nullptr) {}
};

// ============================================================
//  MODULE G - MESSAGE & CONVERSATION NODES
// ============================================================
struct Message
{
    string fromUser;
    string toUser;
    string text;
    string timestamp;
    Message* next;      // stack link (top -> bottom)

    Message(const string& f, const string& t,
        const string& txt, const string& ts)
        : fromUser(f), toUser(t), text(txt),
        timestamp(ts), next(nullptr) {}
};

struct Conversation
{
    string   peerUserName;   // the other participant
    Message* top;            // top of message stack
    Conversation* next;      // linked list of conversations

    explicit Conversation(const string& peer)
        : peerUserName(peer), top(nullptr), next(nullptr) {}
};

// ============================================================
//  MODULE B - EDGE NODE (adjacency list entry)
// ============================================================
struct EdgeNode
{
    string  friendUserName;
    EdgeNode* next;

    explicit EdgeNode(const string& name)
        : friendUserName(name), next(nullptr) {}
};

// ============================================================
//  MODULE A - USER NODE
// ============================================================
struct User
{
    string userName;
    string password;
    string email;
    string bio;
    string lastActive;

    // Module C - each user owns a doubly-linked post list
    Post* postHead;

    // Module B - adjacency list for this user's friendships
    EdgeNode* friendHead;

    // Module G - list of conversations
    Conversation* convHead;

    // Hash-table chaining pointer
    User* next;

    User(const string& uname, const string& pwd,
        const string& mail, const string& b)
        : userName(uname), password(pwd), email(mail), bio(b),
        lastActive(getCurrentTimestamp()),
        postHead(nullptr), friendHead(nullptr),
        convHead(nullptr), next(nullptr) {}
};

// ============================================================
//  MODULE D - STORY NODE (circular linked list)
// ============================================================
struct Story
{
    string userName;
    string storyContent;
    Story* next;

    Story(const string& u, const string& c)
        : userName(u), storyContent(c), next(nullptr) {}
};

// ============================================================
//  MODULE E - NOTIFICATION NODE (queue)
// ============================================================
struct Notification
{
    string message;
    string userName;       // recipient
    string timestamp;
    Notification* next;

    Notification(const string& msg, const string& uname, const string& ts)
        : message(msg), userName(uname), timestamp(ts), next(nullptr) {}
};

// ============================================================
//  MODULE F - AVL TREE NODE
// ============================================================
struct AVLNode
{
    string  key;    // userName OR postID
    int     value;  // activity count OR likes
    int     height;
    AVLNode* left;
    AVLNode* right;

    AVLNode(const string& k, int v)
        : key(k), value(v), height(1),
        left(nullptr), right(nullptr) {}
};

// ============================================================
// ============================================================
//  MODULE A - HASH TABLE (User Directory)
// ============================================================
// ============================================================
const int TABLE_SIZE = 101;   // prime for better distribution

class HashTable
{
    User* table[TABLE_SIZE];

    /*
     * hashFunction(key)
     * Polynomial rolling hash - each character contributes to
     * the index using Horner's method with base 31.
     * Returns an index in [0, TABLE_SIZE).
     */
    int hashFunction(const string& key) const
    {
        long long hash = 0;
        long long base = 31;
        for (char c : key)
            hash = (hash * base + (c - 'a' + 1)) % TABLE_SIZE;
        return (int)((hash + TABLE_SIZE) % TABLE_SIZE);
    }

public:

    HashTable()
    {
        for (int i = 0; i < TABLE_SIZE; i++)
            table[i] = nullptr;
    }

    // ----------------------------------------------------------
    /*
     * registerUser()
     * Hashes the userName to find a bucket; walks the chain to
     * check for duplicates, then prepends a new User node.
     */
    bool registerUser(const string& uname, const string& pwd,
        const string& email, const string& bio)
    {
        if (searchUser(uname) != nullptr)
        {
            cout << "[Error] Username '" << uname << "' already exists.\n";
            return false;
        }
        int idx = hashFunction(uname);
        User* newUser = new User(uname, pwd, email, bio);
        newUser->next = table[idx];
        table[idx] = newUser;
        cout << "[OK] User '" << uname << "' registered successfully.\n";
        return true;
    }

    // ----------------------------------------------------------
    /*
     * searchUser(uname)
     * Hashes uname, then walks the collision chain looking for
     * an exact match. Returns the User* or nullptr if not found.
     */
    User* searchUser(const string& uname) const
    {
        int   idx = hashFunction(uname);
        User* curr = table[idx];
        while (curr)
        {
            if (curr->userName == uname) return curr;
            curr = curr->next;
        }
        return nullptr;
    }

    // ----------------------------------------------------------
    /*
     * loginUser(uname, pwd)
     * Looks up the user by name, then verifies the password.
     * On success sets the global currentUser pointer.
     */
    bool loginUser(const string& uname, const string& pwd)
    {
        User* u = searchUser(uname);
        if (!u)
        {
            cout << "[Error] User not found.\n";
            return false;
        }
        if (u->password != pwd)
        {
            cout << "[Error] Incorrect password.\n";
            return false;
        }
        currentUser = u;
        currentUser->lastActive = getCurrentTimestamp();
        cout << "[OK] Welcome back, " << uname << "!\n";
        return true;
    }

    // ----------------------------------------------------------
    /*
     * removeFromTable(uname)
     * Finds and unlinks the User node from its hash bucket chain.
     * Does NOT free memory (caller handles cleanup via Module H).
     * Returns the detached User* or nullptr.
     */
    User* removeFromTable(const string& uname)
    {
        int   idx = hashFunction(uname);
        User* curr = table[idx];
        User* prev = nullptr;

        while (curr)
        {
            if (curr->userName == uname)
            {
                if (prev) prev->next = curr->next;
                else       table[idx] = curr->next;
                curr->next = nullptr;
                return curr;
            }
            prev = curr;
            curr = curr->next;
        }
        return nullptr;
    }

    // ----------------------------------------------------------
    /*
     * displayAllUsers()
     * Iterates every bucket and every node in the chain,
     * printing a summary of each registered user.
     */
    void displayAllUsers() const
    {
        cout << "\n========== Registered Users ==========\n";
        bool found = false;
        for (int i = 0; i < TABLE_SIZE; i++)
        {
            User* curr = table[i];
            while (curr)
            {
                cout << "  Username : " << curr->userName << "\n"
                    << "  Email    : " << curr->email << "\n"
                    << "  Bio      : " << curr->bio << "\n"
                    << "  Active   : " << curr->lastActive << "\n"
                    << "  ----------\n";
                found = true;
                curr = curr->next;
            }
        }
        if (!found) cout << "  (No users registered)\n";
        cout << "======================================\n";
    }

    // Allow Module H to access raw table for bulk cleanup
    User* getBucket(int idx) const { return table[idx]; }
};

// ============================================================
// ============================================================
//  MODULE F - AVL TREE (Analytics & Ranking)
// ============================================================
// ============================================================
class AVLTree
{
    AVLNode* root;

    // ----------------------------------------------------------
    /*
     * height(n) - safe height getter (handles nullptr)
     */
    int height(AVLNode* n) const
    {
        return n ? n->height : 0;
    }

    /*
     * getBalance(n) - balance factor = height(left) - height(right)
     */
    int getBalance(AVLNode* n) const
    {
        return n ? height(n->left) - height(n->right) : 0;
    }

    /*
     * updateHeight(n) - recalculates height from children
     */
    void updateHeight(AVLNode* n)
    {
        if (n)
            n->height = 1 + max(height(n->left), height(n->right));
    }

    // ----------------------------------------------------------
    /*
     * rotateRight(y)
     * Classic right rotation used to fix left-heavy imbalance.
     * Returns the new subtree root.
     */
    AVLNode* rotateRight(AVLNode* y)
    {
        AVLNode* x = y->left;
        AVLNode* T2 = x->right;

        x->right = y;
        y->left = T2;

        updateHeight(y);
        updateHeight(x);
        return x;
    }

    // ----------------------------------------------------------
    /*
     * rotateLeft(x)
     * Classic left rotation used to fix right-heavy imbalance.
     * Returns the new subtree root.
     */
    AVLNode* rotateLeft(AVLNode* x)
    {
        AVLNode* y = x->right;
        AVLNode* T2 = y->left;

        y->left = x;
        x->right = T2;

        updateHeight(x);
        updateHeight(y);
        return y;
    }

    // ----------------------------------------------------------
    /*
     * balance(node)
     * Checks balance factor and applies the appropriate single
     * or double rotation to restore AVL property.
     */
    AVLNode* balance(AVLNode* node)
    {
        updateHeight(node);
        int bf = getBalance(node);

        // Left-Left
        if (bf > 1 && getBalance(node->left) >= 0)
            return rotateRight(node);

        // Left-Right
        if (bf > 1 && getBalance(node->left) < 0)
        {
            node->left = rotateLeft(node->left);
            return rotateRight(node);
        }

        // Right-Right
        if (bf < -1 && getBalance(node->right) <= 0)
            return rotateLeft(node);

        // Right-Left
        if (bf < -1 && getBalance(node->right) > 0)
        {
            node->right = rotateRight(node->right);
            return rotateLeft(node);
        }

        return node;
    }

    // ----------------------------------------------------------
    /*
     * insertNode(node, key, value)
     * Standard BST insert by key (string), then re-balances on
     * the way back up the recursion stack.
     */
    AVLNode* insertNode(AVLNode* node, const string& key, int value)
    {
        if (!node) return new AVLNode(key, value);

        if (key < node->key)
            node->left = insertNode(node->left, key, value);
        else if (key > node->key)
            node->right = insertNode(node->right, key, value);
        else
            node->value = value;   // duplicate key -- update value

        return balance(node);
    }

    // ----------------------------------------------------------
    /*
     * minValueNode(node)
     * Finds the leftmost (minimum-key) node in a subtree.
     * Helper for delete operation.
     */
    AVLNode* minValueNode(AVLNode* node) const
    {
        AVLNode* curr = node;
        while (curr && curr->left) curr = curr->left;
        return curr;
    }

    // ----------------------------------------------------------
    /*
     * deleteNode(node, key)
     * BST delete with three cases (no child, one child, two children),
     * followed by re-balancing on the way back up.
     */
    AVLNode* deleteNode(AVLNode* node, const string& key)
    {
        if (!node) return nullptr;

        if (key < node->key)
            node->left = deleteNode(node->left, key);
        else if (key > node->key)
            node->right = deleteNode(node->right, key);
        else
        {
            // Node found
            if (!node->left || !node->right)
            {
                AVLNode* temp = node->left ? node->left : node->right;
                delete node;
                return temp;
            }
            // Two children: replace with inorder successor
            AVLNode* succ = minValueNode(node->right);
            node->key = succ->key;
            node->value = succ->value;
            node->right = deleteNode(node->right, succ->key);
        }
        return balance(node);
    }

    // ----------------------------------------------------------
    /*
     * searchNode(node, key)
     * Standard BST search returning node pointer or nullptr.
     */
    AVLNode* searchNode(AVLNode* node, const string& key) const
    {
        if (!node)             return nullptr;
        if (key == node->key)  return node;
        if (key < node->key)  return searchNode(node->left, key);
        return                        searchNode(node->right, key);
    }

    // ----------------------------------------------------------
    /*
     * inorder(node)
     * In-order traversal prints nodes sorted by key (ascending).
     */
    void inorder(AVLNode* node) const
    {
        if (!node) return;
        inorder(node->left);
        cout << "  Key: " << node->key
            << "  |  Value: " << node->value << "\n";
        inorder(node->right);
    }

    // ----------------------------------------------------------
    /*
     * collectAll(node, keys[], values[], count, maxCount)
     * Fills two parallel arrays with all AVL nodes via in-order
     * traversal. Used by getTopK().
     */
    void collectAll(AVLNode* node,
        string keys[], int values[],
        int& count, int maxCount) const
    {
        if (!node || count >= maxCount) return;
        collectAll(node->left, keys, values, count, maxCount);
        if (count < maxCount)
        {
            keys[count] = node->key;
            values[count] = node->value;
            count++;
        }
        collectAll(node->right, keys, values, count, maxCount);
    }

    // ----------------------------------------------------------
    /*
     * rangeHelper(node, minVal, maxVal)
     * Recursively prints AVL nodes whose value falls in [minVal, maxVal].
     */
    void rangeHelper(AVLNode* node, int minVal, int maxVal) const
    {
        if (!node) return;
        rangeHelper(node->left, minVal, maxVal);
        if (node->value >= minVal && node->value <= maxVal)
            cout << "  Key: " << node->key
            << "  |  Value: " << node->value << "\n";
        rangeHelper(node->right, minVal, maxVal);
    }

    // ----------------------------------------------------------
    /*
     * destroyTree(node)
     * Post-order deletion to free all AVL nodes on destruction.
     */
    void destroyTree(AVLNode* node)
    {
        if (!node) return;
        destroyTree(node->left);
        destroyTree(node->right);
        delete node;
    }

public:

    AVLTree() : root(nullptr) {}
    ~AVLTree() { destroyTree(root); }

    void insert(const string& key, int value)
    {
        root = insertNode(root, key, value);
    }

    void remove(const string& key)
    {
        root = deleteNode(root, key);
    }

    AVLNode* search(const string& key) const
    {
        return searchNode(root, key);
    }

    /*
     * updateValue(key, newValue)
     * Finds the node by key and directly sets its value field.
     * O(log n) via searchNode.
     */
    void updateValue(const string& key, int newValue)
    {
        AVLNode* node = searchNode(root, key);
        if (node) node->value = newValue;
    }

    /*
     * incrementValue(key)
     * Increments the value of an existing node by 1.
     * Convenience wrapper used when a post is liked or user posts.
     */
    void incrementValue(const string& key)
    {
        AVLNode* node = searchNode(root, key);
        if (node) node->value++;
    }

    void inorderTraversal() const
    {
        if (!root) { cout << "  (Empty tree)\n"; return; }
        inorder(root);
    }

    /*
     * getTopK(k)
     * Collects all nodes, then runs a simple selection pass to
     * print the K nodes with the highest values.
     * Sufficient for project scale (AVL already O(n log n) build).
     */
    void getTopK(int k) const
    {
        const int MAX_NODES = 1000;
        string keys[MAX_NODES];
        int    vals[MAX_NODES];
        int    count = 0;

        collectAll(root, keys, vals, count, MAX_NODES);

        // Selection sort descending by value (small n expected)
        for (int i = 0; i < count - 1; i++)
            for (int j = i + 1; j < count; j++)
                if (vals[j] > vals[i])
                {
                    swap(vals[i], vals[j]);
                    swap(keys[i], keys[j]);
                }

        int show = min(k, count);
        for (int i = 0; i < show; i++)
            cout << "  #" << i + 1
            << "  Key: " << keys[i]
            << "  |  Value: " << vals[i] << "\n";

        if (show == 0) cout << "  (No data)\n";
    }

    void rangeQuery(int minVal, int maxVal) const
    {
        rangeHelper(root, minVal, maxVal);
    }
};

// Global AVL trees (Module F)
AVLTree userAVL;   // key = userName,  value = activity count
AVLTree postAVL;   // key = postID,    value = likes

// ============================================================
// ============================================================
//  MODULE E - NOTIFICATION QUEUE
// ============================================================
// ============================================================
class NotificationQueue
{
    Notification* front;
    Notification* rear;

public:

    NotificationQueue() : front(nullptr), rear(nullptr) {}

    // ----------------------------------------------------------
    /*
     * enqueue(message, userName)
     * Appends a new Notification to the rear of the queue (FIFO).
     */
    void enqueue(const string& message, const string& userName)
    {
        Notification* newNode =
            new Notification(message, userName, getCurrentTimestamp());

        if (!rear)
            front = rear = newNode;
        else
        {
            rear->next = newNode;
            rear = newNode;
        }
    }

    // ----------------------------------------------------------
    /*
     * dequeue()
     * Removes and deletes the front notification (oldest).
     * Prints an error if the queue is empty.
     */
    void dequeue()
    {
        if (!front)
        {
            cout << "  [Queue Empty] No notifications to process.\n";
            return;
        }
        Notification* temp = front;
        front = front->next;
        if (!front) rear = nullptr;

        cout << "  [Processed] " << temp->message
            << " (for: " << temp->userName << ")\n";
        delete temp;
    }

    // ----------------------------------------------------------
    /*
     * peek()
     * Displays the front notification without removing it.
     */
    void peek() const
    {
        if (!front)
        {
            cout << "  [Queue Empty] No notifications.\n";
            return;
        }
        cout << "  [Next Notification]\n"
            << "  To      : " << front->userName << "\n"
            << "  Message : " << front->message << "\n"
            << "  Time    : " << front->timestamp << "\n";
    }

    // ----------------------------------------------------------
    /*
     * displayAll()
     * Walks the queue from front to rear printing every notification.
     */
    void displayAll() const
    {
        if (!front)
        {
            cout << "  [Queue Empty] No notifications.\n";
            return;
        }
        Notification* curr = front;
        int idx = 1;
        cout << "\n====== Notification Queue ======\n";
        while (curr)
        {
            cout << "  [" << idx++ << "] "
                << curr->message << "\n"
                << "      To   : " << curr->userName << "\n"
                << "      Time : " << curr->timestamp << "\n";
            curr = curr->next;
        }
        cout << "================================\n";
    }
};

NotificationQueue notifQueue;   // Global notification queue

// ============================================================
// ============================================================
//  MODULE A - HASH TABLE INSTANCE  (declared after AVL/Queue)
// ============================================================
// ============================================================
HashTable userTable;

// ============================================================
// ============================================================
//  MODULE B - SOCIAL NETWORK (Graph)
// ============================================================
// ============================================================
class SocialGraph
{
    /*
     * addEdge(user, friendName)
     * Prepends a new EdgeNode to user's adjacency list if the
     * friendship does not already exist.
     */
    void addEdge(User* user, const string& friendName)
    {
        // Check duplicate
        EdgeNode* curr = user->friendHead;
        while (curr)
        {
            if (curr->friendUserName == friendName) return;
            curr = curr->next;
        }
        EdgeNode* newEdge = new EdgeNode(friendName);
        newEdge->next = user->friendHead;
        user->friendHead = newEdge;
    }

    /*
     * removeEdge(user, friendName)
     * Unlinks and deletes the EdgeNode for friendName from user's list.
     */
    void removeEdge(User* user, const string& friendName)
    {
        EdgeNode* curr = user->friendHead;
        EdgeNode* prev = nullptr;

        while (curr)
        {
            if (curr->friendUserName == friendName)
            {
                if (prev) prev->next = curr->next;
                else      user->friendHead = curr->next;
                delete curr;
                return;
            }
            prev = curr;
            curr = curr->next;
        }
    }

public:

    // ----------------------------------------------------------
    /*
     * addFriend(user1Name, user2Name)
     * Verifies both users exist, then adds edges in both directions
     * to represent an undirected friendship.
     */
    void addFriend(const string& user1Name, const string& user2Name)
    {
        User* u1 = userTable.searchUser(user1Name);
        User* u2 = userTable.searchUser(user2Name);

        if (!u1 || !u2)
        {
            cout << "[Error] One or both users not found.\n";
            return;
        }
        if (user1Name == user2Name)
        {
            cout << "[Error] Cannot add yourself as a friend.\n";
            return;
        }
        addEdge(u1, user2Name);
        addEdge(u2, user1Name);
        cout << "[OK] " << user1Name << " and " << user2Name
            << " are now friends.\n";
    }

    // ----------------------------------------------------------
    /*
     * removeFriend(user1Name, user2Name)
     * Removes the edge from both adjacency lists (undirected graph).
     */
    void removeFriend(const string& user1Name, const string& user2Name)
    {
        User* u1 = userTable.searchUser(user1Name);
        User* u2 = userTable.searchUser(user2Name);

        if (!u1 || !u2)
        {
            cout << "[Error] One or both users not found.\n";
            return;
        }
        removeEdge(u1, user2Name);
        removeEdge(u2, user1Name);
        cout << "[OK] Friendship removed between "
            << user1Name << " and " << user2Name << ".\n";
    }

    // ----------------------------------------------------------
    /*
     * displayFriends(userName)
     * Lists every EdgeNode in the user's adjacency list.
     */
    void displayFriends(const string& userName) const
    {
        User* u = userTable.searchUser(userName);
        if (!u)
        {
            cout << "[Error] User not found.\n";
            return;
        }
        cout << "\n-- Friends of " << userName << " --\n";
        EdgeNode* curr = u->friendHead;
        if (!curr) { cout << "  (No friends yet)\n"; return; }
        while (curr)
        {
            cout << "  * " << curr->friendUserName << "\n";
            curr = curr->next;
        }
    }

    // ----------------------------------------------------------
    /*
     * bfsTraversal(startUserName)
     * Breadth-First Search from startUser.
     * Uses a simple array-based queue (no STL) and a visited list
     * built from the hash table.
     *
     * We implement our own queue here using an array of User* pointers
     * with front and rear indices.
     */
    void bfsTraversal(const string& startUserName) const
    {
        User* startUser = userTable.searchUser(startUserName);
        if (!startUser)
        {
            cout << "[Error] Start user not found.\n";
            return;
        }

        // Simple visited tracking using parallel string array
        const int MAX_USERS = 500;
        string visited[MAX_USERS];
        int    visitedCount = 0;

        // Array-based queue
        User* bfsQueue[MAX_USERS];
        int   qFront = 0, qRear = 0;

        // Enqueue start
        bfsQueue[qRear++] = startUser;
        visited[visitedCount++] = startUserName;

        cout << "\n-- BFS from '" << startUserName << "' --\n";

        while (qFront < qRear)
        {
            User* curr = bfsQueue[qFront++];
            cout << "  Visited: " << curr->userName << "\n";

            EdgeNode* edge = curr->friendHead;
            while (edge)
            {
                // Check if already visited
                bool alreadyVisited = false;
                for (int i = 0; i < visitedCount; i++)
                    if (visited[i] == edge->friendUserName)
                    {
                        alreadyVisited = true; break;
                    }

                if (!alreadyVisited)
                {
                    User* neighbor = userTable.searchUser(edge->friendUserName);
                    if (neighbor && qRear < MAX_USERS)
                    {
                        bfsQueue[qRear++] = neighbor;
                        visited[visitedCount++] = edge->friendUserName;
                    }
                }
                edge = edge->next;
            }
        }
    }

    // ----------------------------------------------------------
    /*
     * dfsHelper(user, visited, visitedCount)
     * Recursive DFS helper - marks user visited, then recurses
     * through each unvisited neighbor.
     */
    void dfsHelper(User* user,
        string visited[], int& visitedCount) const
    {
        visited[visitedCount++] = user->userName;
        cout << "  Visited: " << user->userName << "\n";

        EdgeNode* edge = user->friendHead;
        while (edge)
        {
            bool alreadyVisited = false;
            for (int i = 0; i < visitedCount; i++)
                if (visited[i] == edge->friendUserName)
                {
                    alreadyVisited = true; break;
                }

            if (!alreadyVisited)
            {
                User* neighbor = userTable.searchUser(edge->friendUserName);
                if (neighbor)
                    dfsHelper(neighbor, visited, visitedCount);
            }
            edge = edge->next;
        }
    }

    // ----------------------------------------------------------
    /*
     * dfsTraversal(startUserName)
     * Kicks off the recursive DFS from startUser.
     */
    void dfsTraversal(const string& startUserName) const
    {
        User* startUser = userTable.searchUser(startUserName);
        if (!startUser)
        {
            cout << "[Error] Start user not found.\n";
            return;
        }

        const int MAX_USERS = 500;
        string visited[MAX_USERS];
        int    visitedCount = 0;

        cout << "\n-- DFS from '" << startUserName << "' --\n";
        dfsHelper(startUser, visited, visitedCount);
    }

    // ----------------------------------------------------------
    /*
     * removeAllFriendships(userName)
     * Called by Module H during account deletion.
     * Removes userName from every other user's adjacency list,
     * then clears userName's own list.
     */
    void removeAllFriendships(const string& userName)
    {
        User* u = userTable.searchUser(userName);
        if (!u) return;

        // Remove this user from each friend's list
        EdgeNode* edge = u->friendHead;
        while (edge)
        {
            User* friendUser = userTable.searchUser(edge->friendUserName);
            if (friendUser)
                removeEdge(friendUser, userName);
            edge = edge->next;
        }

        // Free this user's own edge list
        EdgeNode* curr = u->friendHead;
        while (curr)
        {
            EdgeNode* tmp = curr;
            curr = curr->next;
            delete tmp;
        }
        u->friendHead = nullptr;
    }
};

SocialGraph socialGraph;   // Global graph instance

// ============================================================
// ============================================================
//  MODULE C - POSTS (per-user doubly linked list)
// ============================================================
// ============================================================

// Global post counter for unique IDs
int postCounter = 1;

/*
 * generatePostID()
 * Creates a unique post identifier like "POST_001".
 */
string generatePostID()
{
    string id = "POST_";
    int n = postCounter++;
    if (n < 10)        id += "00" + to_string(n);
    else if (n < 100)  id += "0" + to_string(n);
    else               id += to_string(n);
    return id;
}

class PostManager
{
public:

    // ----------------------------------------------------------
    /*
     * createPost(content)
     * Prepends a new Post to currentUser's doubly linked list,
     * inserts it into the post AVL tree, increments user activity,
     * and queues a notification to the user themselves (placeholder
     * for friend-feed notifications).
     */
    void createPost(const string& content)
    {
        if (!currentUser)
        {
            cout << "[Error] Not logged in.\n";
            return;
        }
        string id = generatePostID();
        Post* newPost = new Post(id, content, currentUser->userName);

        // Prepend to doubly linked list (newest first)
        newPost->next = currentUser->postHead;
        if (currentUser->postHead)
            currentUser->postHead->prev = newPost;
        currentUser->postHead = newPost;

        // Module F - AVL inserts
        postAVL.insert(id, 0);
        userAVL.incrementValue(currentUser->userName);

        cout << "[OK] Post created with ID: " << id << "\n";
    }

    // ----------------------------------------------------------
    /*
     * deletePost(postID)
     * Searches currentUser's post list for postID, unlinks and
     * frees the node, then removes it from the AVL tree.
     */
    void deletePost(const string& postID)
    {
        if (!currentUser)
        {
            cout << "[Error] Not logged in.\n";
            return;
        }

        Post* curr = currentUser->postHead;
        while (curr)
        {
            if (curr->postID == postID)
            {
                // Unlink
                if (curr->prev) curr->prev->next = curr->next;
                else            currentUser->postHead = curr->next;
                if (curr->next) curr->next->prev = curr->prev;

                postAVL.remove(postID);
                cout << "[OK] Post '" << postID << "' deleted.\n";
                delete curr;
                return;
            }
            curr = curr->next;
        }
        cout << "[Error] Post not found.\n";
    }

    // ----------------------------------------------------------
    /*
     * displayMyPosts()
     * Traverses currentUser's post list from head and prints each.
     */
    void displayMyPosts() const
    {
        if (!currentUser)
        {
            cout << "[Error] Not logged in.\n";
            return;
        }
        cout << "\n===== Posts by " << currentUser->userName << " =====\n";
        Post* curr = currentUser->postHead;
        if (!curr) { cout << "  (No posts yet)\n"; return; }
        while (curr)
        {
            cout << "  ID      : " << curr->postID << "\n"
                << "  Content : " << curr->content << "\n"
                << "  Likes   : " << curr->likes << "\n"
                << "  ---------\n";
            curr = curr->next;
        }
    }

    // ----------------------------------------------------------
    /*
     * navigateFeed()
     * Interactive feed navigator. Starts at the head of
     * currentUser's post list; 'n' moves forward, 'p' moves back.
     */
    void navigateFeed() const
    {
        if (!currentUser)
        {
            cout << "[Error] Not logged in.\n";
            return;
        }
        Post* curr = currentUser->postHead;
        if (!curr)
        {
            cout << "  (No posts to display)\n";
            return;
        }

        while (true)
        {
            cout << "\n  --- Post ---\n"
                << "  ID      : " << curr->postID << "\n"
                << "  Content : " << curr->content << "\n"
                << "  Likes   : " << curr->likes << "\n"
                << "  [n] Next  [p] Previous  [q] Quit\n"
                << "  Choice: ";

            char ch;
            cin >> ch;

            if (ch == 'n' || ch == 'N')
            {
                if (curr->next) curr = curr->next;
                else cout << "  (End of feed)\n";
            }
            else if (ch == 'p' || ch == 'P')
            {
                if (curr->prev) curr = curr->prev;
                else cout << "  (Beginning of feed)\n";
            }
            else if (ch == 'q' || ch == 'Q')
                break;
            else
                cout << "  Invalid key.\n";
        }
    }

    // ----------------------------------------------------------
    /*
     * likePost(ownerName, postID)
     * Finds the post in ownerName's list, increments its like count,
     * updates the AVL tree, and sends a notification to the owner.
     */
    void likePost(const string& ownerName, const string& postID)
    {
        if (!currentUser)
        {
            cout << "[Error] Not logged in.\n";
            return;
        }
        User* owner = userTable.searchUser(ownerName);
        if (!owner)
        {
            cout << "[Error] User not found.\n";
            return;
        }

        Post* curr = owner->postHead;
        while (curr)
        {
            if (curr->postID == postID)
            {
                curr->likes++;
                postAVL.updateValue(postID, curr->likes);

                // Notification to owner
                string msg = currentUser->userName +
                    " liked your post [" + postID + "]";
                notifQueue.enqueue(msg, ownerName);

                cout << "[OK] Post liked! Total likes: " << curr->likes << "\n";
                return;
            }
            curr = curr->next;
        }
        cout << "[Error] Post not found.\n";
    }

    // ----------------------------------------------------------
    /*
     * deleteAllPostsOfUser(userName)
     * Frees the entire post list of a user and removes each post
     * from the AVL tree. Called by Module H on account deletion.
     */
    void deleteAllPostsOfUser(User* user)
    {
        Post* curr = user->postHead;
        while (curr)
        {
            Post* tmp = curr;
            curr = curr->next;
            postAVL.remove(tmp->postID);
            delete tmp;
        }
        user->postHead = nullptr;
    }
};

PostManager postManager;

// ============================================================
// ============================================================
//  MODULE D - STORIES (circular linked list)
// ============================================================
// ============================================================
class StoryManager
{
    Story* tail;   // tail->next == head (circular)

public:

    StoryManager() : tail(nullptr) {}

    // ----------------------------------------------------------
    /*
     * addStory(content)
     * Inserts a new Story after the current tail, maintaining
     * the circular structure. New node becomes the new tail.
     */
    void addStory(const string& content)
    {
        if (!currentUser)
        {
            cout << "[Error] Not logged in.\n";
            return;
        }
        Story* newStory = new Story(currentUser->userName, content);

        if (!tail)
        {
            newStory->next = newStory;   // points to itself
            tail = newStory;
        }
        else
        {
            newStory->next = tail->next; // new->next = head
            tail->next = newStory;   // old tail->next = new
            tail = newStory;   // advance tail
        }
        cout << "[OK] Story added by " << currentUser->userName << ".\n";
    }

    // ----------------------------------------------------------
    /*
     * viewStories(cycles)
     * Starts from head (tail->next) and prints 'cycles' full
     * loops through the circular list, simulating cyclic display.
     */
    void viewStories(int cycles = 2) const
    {
        if (!tail)
        {
            cout << "  (No stories available)\n";
            return;
        }

        Story* head = tail->next;
        Story* curr = head;

        cout << "\n====== Stories (looping " << cycles << " cycle(s)) ======\n";
        for (int i = 0; i < cycles; i++)
        {
            Story* start = head;
            do
            {
                cout << "  [@" << curr->userName << "] "
                    << curr->storyContent << "\n";
                curr = curr->next;
            } while (curr != start);

            if (i < cycles - 1)
                cout << "  --- (loop) ---\n";
        }
        cout << "========================================\n";
    }
};

StoryManager storyManager;

// ============================================================
// ============================================================
//  MODULE G - MESSAGING (stack per conversation)
// ============================================================
// ============================================================
class MessagingSystem
{
    // ----------------------------------------------------------
    /*
     * findConversation(user, peerName)
     * Walks user's conversation list to find the conversation
     * with peerName. Returns nullptr if not found.
     */
    Conversation* findConversation(User* user, const string& peerName) const
    {
        Conversation* curr = user->convHead;
        while (curr)
        {
            if (curr->peerUserName == peerName) return curr;
            curr = curr->next;
        }
        return nullptr;
    }

    // ----------------------------------------------------------
    /*
     * getOrCreateConversation(user, peerName)
     * Returns existing Conversation or prepends a new one.
     */
    Conversation* getOrCreateConversation(User* user, const string& peerName)
    {
        Conversation* conv = findConversation(user, peerName);
        if (!conv)
        {
            conv = new Conversation(peerName);
            conv->next = user->convHead;
            user->convHead = conv;
        }
        return conv;
    }

    // ----------------------------------------------------------
    /*
     * pushMessage(conv, msg)
     * Pushes a new Message onto the conversation's stack (LIFO).
     */
    void pushMessage(Conversation* conv, Message* msg)
    {
        msg->next = conv->top;
        conv->top = msg;
    }

public:

    // ----------------------------------------------------------
    /*
     * sendMessage(toUserName, text)
     * Validates sender (currentUser) and receiver exist, then
     * pushes the message onto both users' conversation stacks and
     * enqueues a notification for the receiver.
     */
    void sendMessage(const string& toUserName, const string& text)
    {
        if (!currentUser)
        {
            cout << "[Error] Not logged in.\n";
            return;
        }
        User* receiver = userTable.searchUser(toUserName);
        if (!receiver)
        {
            cout << "[Error] Receiver not found.\n";
            return;
        }
        if (currentUser->userName == toUserName)
        {
            cout << "[Error] Cannot message yourself.\n";
            return;
        }

        string ts = getCurrentTimestamp();

        // Push onto sender's conversation
        Conversation* senderConv =
            getOrCreateConversation(currentUser, toUserName);
        pushMessage(senderConv,
            new Message(currentUser->userName, toUserName, text, ts));

        // Push onto receiver's conversation (same message)
        Conversation* receiverConv =
            getOrCreateConversation(receiver, currentUser->userName);
        pushMessage(receiverConv,
            new Message(currentUser->userName, toUserName, text, ts));

        // Notification
        string notif = currentUser->userName + " sent you a message.";
        notifQueue.enqueue(notif, toUserName);

        cout << "[OK] Message sent to " << toUserName << ".\n";
    }

    // ----------------------------------------------------------
    /*
     * viewLatestMessage(peerName)
     * Peeks at the top of the message stack for the conversation
     * with peerName (does not remove it).
     */
    void viewLatestMessage(const string& peerName) const
    {
        if (!currentUser)
        {
            cout << "[Error] Not logged in.\n";
            return;
        }
        Conversation* conv = findConversation(currentUser, peerName);
        if (!conv || !conv->top)
        {
            cout << "  (No messages with " << peerName << ")\n";
            return;
        }
        Message* top = conv->top;
        cout << "\n  -- Latest Message with " << peerName << " --\n"
            << "  From : " << top->fromUser << "\n"
            << "  Text : " << top->text << "\n"
            << "  Time : " << top->timestamp << "\n";
    }

    // ----------------------------------------------------------
    /*
     * popMessage(peerName)
     * Pops (removes and shows) the top message from currentUser's
     * conversation stack with peerName. LIFO order.
     */
    void popMessage(const string& peerName)
    {
        if (!currentUser)
        {
            cout << "[Error] Not logged in.\n";
            return;
        }
        Conversation* conv = findConversation(currentUser, peerName);
        if (!conv || !conv->top)
        {
            cout << "  (No messages to pop with " << peerName << ")\n";
            return;
        }
        Message* top = conv->top;
        conv->top = top->next;

        cout << "\n  [Popped Message]\n"
            << "  From : " << top->fromUser << "\n"
            << "  Text : " << top->text << "\n"
            << "  Time : " << top->timestamp << "\n";
        delete top;
    }

    // ----------------------------------------------------------
    /*
     * displayConversation(peerName)
     * Prints all messages in the stack (top = most recent first).
     */
    void displayConversation(const string& peerName) const
    {
        if (!currentUser)
        {
            cout << "[Error] Not logged in.\n";
            return;
        }
        Conversation* conv = findConversation(currentUser, peerName);
        if (!conv || !conv->top)
        {
            cout << "  (No conversation with " << peerName << ")\n";
            return;
        }

        cout << "\n===== Conversation with " << peerName << " =====\n";
        Message* curr = conv->top;
        while (curr)
        {
            cout << "  [" << curr->timestamp << "] "
                << curr->fromUser << " -> " << curr->toUser << "\n"
                << "  " << curr->text << "\n"
                << "  -----\n";
            curr = curr->next;
        }
    }

    // ----------------------------------------------------------
    /*
     * deleteAllConversations(user)
     * Frees every conversation and every message stack for user.
     * Called by Module H on account deletion.
     */
    void deleteAllConversations(User* user)
    {
        Conversation* conv = user->convHead;
        while (conv)
        {
            // Free message stack
            Message* msg = conv->top;
            while (msg)
            {
                Message* tmp = msg;
                msg = msg->next;
                delete tmp;
            }
            Conversation* tmp = conv;
            conv = conv->next;
            delete tmp;
        }
        user->convHead = nullptr;
    }
};

MessagingSystem messagingSystem;

// ============================================================
// ============================================================
//  MODULE H - INTEGRATION (Delete User Cascade)
// ============================================================
// ============================================================

/*
 * deleteUserAccount(userName)
 * Full cascading delete when a user is removed:
 *   1. Remove from hash table
 *   2. Remove all friendships (graph)
 *   3. Delete all posts (doubly linked list + AVL)
 *   4. Delete all conversations (message stacks)
 *   5. Remove user from user AVL tree
 *   6. Free User node
 * If currentUser is deleted, currentUser is set to nullptr.
 */
void deleteUserAccount(const string& userName)
{
    User* u = userTable.removeFromTable(userName);
    if (!u)
    {
        cout << "[Error] User '" << userName << "' not found.\n";
        return;
    }

    // 2. Graph cleanup
    socialGraph.removeAllFriendships(userName);

    // 3. Posts cleanup
    postManager.deleteAllPostsOfUser(u);

    // 4. Messages cleanup
    messagingSystem.deleteAllConversations(u);

    // 5. AVL cleanup
    userAVL.remove(userName);

    // 6. Clear global pointer if it was this user
    if (currentUser && currentUser->userName == userName)
        currentUser = nullptr;

    cout << "[OK] User '" << userName << "' and all associated data deleted.\n";
    delete u;
}

// ============================================================
// ============================================================
//  MENU HELPERS
// ============================================================
// ============================================================

/*
 * printHeader()
 * Prints the login status banner at the top of every menu.
 */
void printHeader()
{
    cout << "\n";
    if (currentUser)
        cout << "  Logged in as: " << currentUser->userName << "\n";
    else
        cout << "  Not logged in\n";
}

/*
 * getLine(prompt)
 * Prompts for and returns a full line of input, handling the
 * trailing newline left by previous cin >> calls.
 */
string getLine(const string& prompt)
{
    cout << prompt;
    string s;
    // If there's an unread newline left over from cin >> , discard it
    if (cin.peek() == '\n') cin.get();
    getline(cin, s);
    return s;
}

// ============================================================
//  SUB-MENU: User Management
// ============================================================
void menuUserManagement()
{
    while (true)
    {
        printHeader();
        cout << "\n===== User Management =====\n"
            << "  1. Register User\n"
            << "  2. Login\n"
            << "  3. Logout\n"
            << "  4. Delete User\n"
            << "  5. Search User\n"
            << "  6. Display All Users\n"
            << "  7. Back\n"
            << "  Choice: ";

        int ch; cin >> ch;
        string uname, pwd, email, bio;

        switch (ch)
        {
        case 1:
            uname = getLine("  Username : ");
            pwd = getLine("  Password : ");
            email = getLine("  Email    : ");
            bio = getLine("  Bio      : ");
            if (userTable.registerUser(uname, pwd, email, bio))
                userAVL.insert(uname, 0);
            break;

        case 2:
            if (currentUser)
            {
                cout << "[Info] Already logged in as '"
                    << currentUser->userName << "'. Logout first.\n";
                break;
            }
            uname = getLine("  Username : ");
            pwd = getLine("  Password : ");
            userTable.loginUser(uname, pwd);
            break;

        case 3:
            if (!currentUser)
                cout << "[Info] No user is logged in.\n";
            else
            {
                cout << "[OK] Logged out from '"
                    << currentUser->userName << "'.\n";
                currentUser = nullptr;
            }
            break;

        case 4:
            uname = getLine("  Username to delete: ");
            deleteUserAccount(uname);
            break;

        case 5:
        {
            uname = getLine("  Search username: ");
            User* found = userTable.searchUser(uname);
            if (found)
                cout << "  Found - Username: " << found->userName
                << "  |  Email: " << found->email
                << "  |  Bio: " << found->bio << "\n";
            else
                cout << "  User not found.\n";
            break;
        }

        case 6:
            userTable.displayAllUsers();
            break;

        case 7:
            return;

        default:
            cout << "  Invalid choice.\n";
        }
    }
}

// ============================================================
//  SUB-MENU: Social Network
// ============================================================
void menuSocialNetwork()
{
    while (true)
    {
        printHeader();
        cout << "\n===== Social Network =====\n"
            << "  1. Add Friend\n"
            << "  2. Remove Friend\n"
            << "  3. View Friends\n"
            << "  4. BFS Traversal\n"
            << "  5. DFS Traversal\n"
            << "  6. Back\n"
            << "  Choice: ";

        int ch; cin >> ch;
        string u1, u2;

        switch (ch)
        {
        case 1:
            u1 = getLine("  User 1: ");
            u2 = getLine("  User 2: ");
            socialGraph.addFriend(u1, u2);
            break;
        case 2:
            u1 = getLine("  User 1: ");
            u2 = getLine("  User 2: ");
            socialGraph.removeFriend(u1, u2);
            break;
        case 3:
            u1 = getLine("  Username: ");
            socialGraph.displayFriends(u1);
            break;
        case 4:
            u1 = getLine("  Start user: ");
            socialGraph.bfsTraversal(u1);
            break;
        case 5:
            u1 = getLine("  Start user: ");
            socialGraph.dfsTraversal(u1);
            break;
        case 6:
            return;
        default:
            cout << "  Invalid choice.\n";
        }
    }
}

// ============================================================
//  SUB-MENU: Posts
// ============================================================
void menuPosts()
{
    while (true)
    {
        printHeader();
        cout << "\n===== Posts & Feed =====\n"
            << "  1. Create Post\n"
            << "  2. Delete Post\n"
            << "  3. View My Posts\n"
            << "  4. Navigate Feed (Next/Prev)\n"
            << "  5. Like a Post\n"
            << "  6. Back\n"
            << "  Choice: ";

        int ch; cin >> ch;

        switch (ch)
        {
        case 1:
        {
            string content = getLine("  Post content: ");
            postManager.createPost(content);
            break;
        }
        case 2:
        {
            string pid = getLine("  Post ID to delete: ");
            postManager.deletePost(pid);
            break;
        }
        case 3:
            postManager.displayMyPosts();
            break;
        case 4:
            postManager.navigateFeed();
            break;
        case 5:
        {
            string owner = getLine("  Post owner username: ");
            string pid = getLine("  Post ID: ");
            postManager.likePost(owner, pid);
            break;
        }
        case 6:
            return;
        default:
            cout << "  Invalid choice.\n";
        }
    }
}

// ============================================================
//  SUB-MENU: Stories
// ============================================================
void menuStories()
{
    while (true)
    {
        printHeader();
        cout << "\n===== Stories =====\n"
            << "  1. Add Story\n"
            << "  2. View Stories\n"
            << "  3. Back\n"
            << "  Choice: ";

        int ch; cin >> ch;

        switch (ch)
        {
        case 1:
        {
            string content = getLine("  Story content: ");
            storyManager.addStory(content);
            break;
        }
        case 2:
            storyManager.viewStories(2);
            break;
        case 3:
            return;
        default:
            cout << "  Invalid choice.\n";
        }
    }
}

// ============================================================
//  SUB-MENU: Notifications
// ============================================================
void menuNotifications()
{
    while (true)
    {
        printHeader();
        cout << "\n===== Notifications =====\n"
            << "  1. View All Notifications\n"
            << "  2. Peek Next Notification\n"
            << "  3. Process (Dequeue) Notification\n"
            << "  4. Back\n"
            << "  Choice: ";

        int ch; cin >> ch;

        switch (ch)
        {
        case 1:
            notifQueue.displayAll();
            break;
        case 2:
            notifQueue.peek();
            break;
        case 3:
            notifQueue.dequeue();
            break;
        case 4:
            return;
        default:
            cout << "  Invalid choice.\n";
        }
    }
}

// ============================================================
//  SUB-MENU: Analytics
// ============================================================
void menuAnalytics()
{
    while (true)
    {
        printHeader();
        cout << "\n===== Analytics & Ranking =====\n"
            << "  1. Show Top Active Users\n"
            << "  2. Show Most Liked Posts\n"
            << "  3. Display Sorted Users (In-order)\n"
            << "  4. Display Sorted Posts (In-order)\n"
            << "  5. Range Query on Users\n"
            << "  6. Range Query on Posts\n"
            << "  7. Back\n"
            << "  Choice: ";

        int ch; cin >> ch;

        switch (ch)
        {
        case 1:
        {
            int k;
            cout << "  Show top how many users? ";
            cin >> k;
            cout << "\n-- Top " << k << " Active Users --\n";
            userAVL.getTopK(k);
            break;
        }
        case 2:
        {
            int k;
            cout << "  Show top how many posts? ";
            cin >> k;
            cout << "\n-- Top " << k << " Liked Posts --\n";
            postAVL.getTopK(k);
            break;
        }
        case 3:
            cout << "\n-- All Users (sorted by username) --\n";
            userAVL.inorderTraversal();
            break;
        case 4:
            cout << "\n-- All Posts (sorted by postID) --\n";
            postAVL.inorderTraversal();
            break;
        case 5:
        {
            int mn, mx;
            cout << "  Min activity count: "; cin >> mn;
            cout << "  Max activity count: "; cin >> mx;
            cout << "\n-- Users with activity in [" << mn << ", " << mx << "] --\n";
            userAVL.rangeQuery(mn, mx);
            break;
        }
        case 6:
        {
            int mn, mx;
            cout << "  Min likes: "; cin >> mn;
            cout << "  Max likes: "; cin >> mx;
            cout << "\n-- Posts with likes in [" << mn << ", " << mx << "] --\n";
            postAVL.rangeQuery(mn, mx);
            break;
        }
        case 7:
            return;
        default:
            cout << "  Invalid choice.\n";
        }
    }
}

// ============================================================
//  SUB-MENU: Messaging
// ============================================================
void menuMessaging()
{
    while (true)
    {
        printHeader();
        cout << "\n===== Messaging System =====\n"
            << "  1. Send Message\n"
            << "  2. View Latest Message\n"
            << "  3. Pop (Remove) Latest Message\n"
            << "  4. View Full Conversation\n"
            << "  5. Back\n"
            << "  Choice: ";

        int ch; cin >> ch;
        string peer, text;

        switch (ch)
        {
        case 1:
            peer = getLine("  Recipient username: ");
            text = getLine("  Message text      : ");
            messagingSystem.sendMessage(peer, text);
            break;
        case 2:
            peer = getLine("  Peer username: ");
            messagingSystem.viewLatestMessage(peer);
            break;
        case 3:
            peer = getLine("  Peer username: ");
            messagingSystem.popMessage(peer);
            break;
        case 4:
            peer = getLine("  Peer username: ");
            messagingSystem.displayConversation(peer);
            break;
        case 5:
            return;
        default:
            cout << "  Invalid choice.\n";
        }
    }
}

// ============================================================
// ============================================================
//  MAIN
// ============================================================
// ============================================================
int main()
{
    while (true)
    {
        printHeader();
        cout << "\n================ MAIN MENU =================\n"
            << "  1. User Management     (Hash Table)\n"
            << "  2. Social Network      (Graph)\n"
            << "  3. Posts & Feed        (Linked Lists)\n"
            << "  4. Stories             (Circular List)\n"
            << "  5. Notifications       (Queue)\n"
            << "  6. Analytics & Ranking (AVL Tree)\n"
            << "  7. Messaging System    (Stack)\n"
            << "  8. Exit\n"
            << "============================================\n"
            << "  Choice: ";

        int ch; cin >> ch;

        switch (ch)
        {
        case 1: menuUserManagement(); break;
        case 2: menuSocialNetwork();  break;
        case 3: menuPosts();          break;
        case 4: menuStories();        break;
        case 5: menuNotifications();  break;
        case 6: menuAnalytics();      break;
        case 7: menuMessaging();      break;
        case 8:
            cout << "\n  Goodbye!\n";
            return 0;
        default:
            cout << "  Invalid choice. Try again.\n";
        }
    }
}