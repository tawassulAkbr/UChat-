#ifndef SOCIAL_NETWORK_H
#define SOCIAL_NETWORK_H

#include "structures.h"
#include "user.h"
#include "graph.h"



class SocialNetwork {
private:
    User users[MAX_USERS];
    int userCount;

    // Map userID -> slot index 
    IntIntMap idToSlot;

    // Weighted friendship graph 
    Graph graph;

    //  Messaging: per-slot inbox 
    LinkedList<Message> inboxes[MAX_USERS];
    int globalTimestamp;
    int postIDCounter;

    //  Posts storage 
    DynamicArray<Post> posts;

    //  Activity undo stack 
    Stack<ActivityEntry> undoStacks[MAX_USERS];

    // message send from one to other user
    int** messageCount;


    int findUserSlot(int userID) const {
        return idToSlot.get(userID);
    }

    bool userExists(int userID) const { return findUserSlot(userID) != -1; }

    int getMessageCountBetween(int uid1, int uid2) const {
        int s1 = findUserSlot(uid1), s2 = findUserSlot(uid2);
        if (s1 == -1 || s2 == -1) return 0;
        return messageCount[s1][s2] + messageCount[s2][s1];
    }

    // common interests + message volume + interaction frequency proxy
    int computeWeight(int uid1, int uid2) const {
        int s1 = findUserSlot(uid1), s2 = findUserSlot(uid2);
        if (s1 == -1 || s2 == -1) return 1;

        int common = users[s1].commonInterests(users[s2]);
        int msgs = messageCount[s1][s2] + messageCount[s2][s1];

        //  active users + direct msgs
        int interact = (users[s1].activityScore + users[s2].activityScore) / 10;

        int w = 1;
        w += common * 10;
        w += msgs * 2;
        w += interact;
        if (w < 1) w = 1;
        return w;
    }

    void clearInteractionRowCol(int removedSlot) {
        if (!messageCount) return;
        for (int i = 0; i < MAX_USERS; i++) {
            messageCount[removedSlot][i] = 0;
            messageCount[i][removedSlot] = 0;
        }
    }

public:
    SocialNetwork()
        : userCount(0), idToSlot(MAX_USERS, -1), globalTimestamp(0), postIDCounter(1), messageCount(nullptr) {
        // Allocate large matrix on heap to avoid stack overflow
        messageCount = new int* [MAX_USERS];
        for (int i = 0; i < MAX_USERS; i++) {
            messageCount[i] = new int[MAX_USERS];
            for (int j = 0; j < MAX_USERS; j++) messageCount[i][j] = 0;
        }
    }

    ~SocialNetwork() {
        if (!messageCount) return;
        for (int i = 0; i < MAX_USERS; i++) delete[] messageCount[i];
        delete[] messageCount;
        messageCount = nullptr;
    }


    // user network management
    bool addUser(int id, const string& name, int age) {
        if (id < 0 || id >= MAX_USERS) {
            cout << "[Error] User ID must be in range 0.." << (MAX_USERS - 1) << ".\n";
            return false;
        }
        if (userCount >= MAX_USERS) {
            cout << "[Error] Max user limit reached.\n";
            return false;
        }
        if (userExists(id)) {
            cout << "[Error] User ID " << id << " already exists.\n";
            return false;
        }

        users[userCount] = User(id, name, age);
        idToSlot.set(id, userCount);
        userCount++;

        graph.addNode(id);
        cout << "[+] User '" << name << "' (ID:" << id << ") added.\n";
        return true;
    }

    bool removeUser(int userID) {
        int slot = findUserSlot(userID);
        if (slot == -1) { cout << "[Error] User not found.\n"; return false; }

        // Remove from graph first
        graph.removeNode(userID);

        // Clear slot-owned data
        inboxes[slot].clear();
        while (!undoStacks[slot].empty()) undoStacks[slot].pop();
        clearInteractionRowCol(slot);

        // Remove mapping for this ID
        idToSlot.erase(userID);

        // If not last, move last user into this slot + migrate slot-owned data
        int last = userCount - 1;
        if (slot != last) {
            int movedID = users[last].userID;

            users[slot] = users[last];
            idToSlot.set(movedID, slot);

            // Move inbox and undo stack 
            inboxes[slot] = inboxes[last];
            inboxes[last].clear();

            undoStacks[slot] = undoStacks[last];
            while (!undoStacks[last].empty()) undoStacks[last].pop();

            // Move interaction matrix row/col for the moved slot
            for (int i = 0; i < MAX_USERS; i++) {
                messageCount[slot][i] = messageCount[last][i];
                messageCount[i][slot] = messageCount[i][last];
                messageCount[last][i] = 0;
                messageCount[i][last] = 0;
            }
        }

        userCount--;
        cout << "[-] User ID " << userID << " removed.\n";
        return true;
    }

    void addInterestToUser(int userID, const string& interest) {
        int slot = findUserSlot(userID);
        if (slot == -1) { cout << "[Error] User not found.\n"; return; }
        users[slot].addInterest(interest);

        // Update friendship weights for existing friends based on updated interests & interactions
        DynamicArray<int> friends = graph.getNeighbors(userID);
        for (int i = 0; i < friends.size(); i++) {
            int w = computeWeight(userID, friends[i]);
            graph.addEdge(userID, friends[i], w);
        }
        cout << "[+] Interest '" << interest << "' added to user " << userID << ".\n";
    }


    // weighted friendship graph
    bool addFriendship(int uid1, int uid2) {
        if (!userExists(uid1) || !userExists(uid2)) {
            cout << "[Error] One or both users not found.\n";
            return false;
        }
        if (uid1 == uid2) { cout << "[Error] Cannot friend yourself.\n"; return false; }
        if (graph.areFriends(uid1, uid2)) {
            cout << "[Info] Already friends.\n"; return false;
        }

        int weight = computeWeight(uid1, uid2);
        graph.addEdge(uid1, uid2, weight);

        int s1 = findUserSlot(uid1), s2 = findUserSlot(uid2);
        undoStacks[s1].push(ActivityEntry(ActivityEntry::FRIEND_ADD, uid1, uid2));
        undoStacks[s2].push(ActivityEntry(ActivityEntry::FRIEND_ADD, uid2, uid1));

        cout << "[+] Friendship added: User " << uid1
            << " <-> User " << uid2 << " (weight=" << weight << ")\n";
        return true;
    }

    bool removeFriendship(int uid1, int uid2) {
        if (!userExists(uid1) || !userExists(uid2)) {
            cout << "[Error] One or both users not found.\n";
            return false;
        }
        if (!graph.areFriends(uid1, uid2)) {
            cout << "[Error] Not friends.\n"; return false;
        }
        graph.removeEdge(uid1, uid2);

        int s1 = findUserSlot(uid1), s2 = findUserSlot(uid2);
        undoStacks[s1].push(ActivityEntry(ActivityEntry::FRIEND_REMOVE, uid1, uid2));
        undoStacks[s2].push(ActivityEntry(ActivityEntry::FRIEND_REMOVE, uid2, uid1));

        cout << "[-] Friendship removed: User " << uid1 << " <-> User " << uid2 << "\n";
        return true;
    }

    void displayFriends(int userID) const {
        int slot = findUserSlot(userID);
        if (slot == -1) { cout << "[Error] User not found.\n"; return; }
        DynamicArray<Edge> edges = graph.getEdges(userID);
        cout << "\n=== Friends of User " << userID << " (" << users[slot].name << ") ===\n";
        if (edges.empty()) { cout << "  No friends yet.\n"; return; }
        for (int i = 0; i < edges.size(); i++) {
            int fs = findUserSlot(edges[i].to);
            cout << "  -> User " << edges[i].to;
            if (fs != -1) cout << " (" << users[fs].name << ")";
            cout << " | Strength: " << edges[i].weight << "\n";
        }
    }

    // friend recommendation system, using mutual and interest based

    void recommendFriends(int userID, int topK = 5) const {
        int slot = findUserSlot(userID);
        if (slot == -1) { cout << "[Error] User not found.\n"; return; }

        bool* isFriend = new bool[MAX_USERS];
        for (int i = 0; i < MAX_USERS; i++) isFriend[i] = false;

        DynamicArray<int> myFriends = graph.getNeighbors(userID);
        for (int i = 0; i < myFriends.size(); i++) {
            int fid = myFriends[i];
            if (fid >= 0 && fid < MAX_USERS) isFriend[fid] = true;
        }

        MaxHeap<int> heap(userCount + 1);

        for (int i = 0; i < userCount; i++) {
            int cid = users[i].userID;
            if (cid == userID) continue;
            if (cid >= 0 && cid < MAX_USERS && isFriend[cid]) continue;

            int mutuals = 0;
            DynamicArray<int> candidateFriends = graph.getNeighbors(cid);
            for (int j = 0; j < myFriends.size(); j++)
                for (int k = 0; k < candidateFriends.size(); k++)
                    if (myFriends[j] == candidateFriends[k]) mutuals++;

            int shared = users[slot].commonInterests(users[i]);
            int directMsgs = getMessageCountBetween(userID, cid);

            int score = mutuals * 30 + shared * 15 + directMsgs * 5 + users[i].activityScore;
            heap.insert(cid, score);
        }

        cout << "\n=== Friend Recommendations for " << users[slot].name << " ===\n";
        int shown = 0;
        while (!heap.empty() && shown < topK) {
            int cid = heap.extractMax();
            int cs = findUserSlot(cid);
            DynamicArray<int> cf = graph.getNeighbors(cid);
            int mutuals = 0;
            for (int j = 0; j < myFriends.size(); j++)
                for (int k = 0; k < cf.size(); k++)
                    if (myFriends[j] == cf[k]) mutuals++;
            int shared = (cs != -1) ? users[slot].commonInterests(users[cs]) : 0;
            int directMsgs = getMessageCountBetween(userID, cid);

            if (cs != -1) {
                cout << "  " << (shown + 1) << ". " << users[cs].name
                    << " (ID:" << cid << ")"
                    << " | Mutuals: " << mutuals
                    << " | Shared Interests: " << shared
                    << " | Direct Msgs: " << directMsgs << "\n";
                shown++;
            }
        }
        if (shown == 0) cout << "  No recommendations available.\n";

        delete[] isFriend;
    }

    // shortest connection path

    void findStrongestPath(int src, int dst) const {
        if (!userExists(src) || !userExists(dst)) {
            cout << "[Error] User(s) not found.\n"; return;
        }
        DynamicArray<int> path = graph.strongestPath(src, dst);
        cout << "\n=== Strongest Connection Path: User "
            << src << " -> User " << dst << " ===\n";
        if (path.empty()) {
            cout << "  No path found (users not connected).\n"; return;
        }
        int totalWeight = 0;
        for (int i = 0; i < path.size(); i++) {
            int s = findUserSlot(path[i]);
            cout << (s != -1 ? users[s].name : "?") << " (ID:" << path[i] << ")";
            if (i < path.size() - 1) {
                int w = graph.getWeight(path[i], path[i + 1]);
                totalWeight += w;
                cout << " --[" << w << "]--> ";
            }
        }
        cout << "\n  Total Strength: " << totalWeight << "\n";
    }

    // messaging system

    bool sendMessage(int senderID, int receiverID, const string& content) {
        if (!userExists(senderID) || !userExists(receiverID)) {
            cout << "[Error] User(s) not found.\n"; return false;
        }

        int sslot = findUserSlot(senderID);
        int rslot = findUserSlot(receiverID);

        Message msg(senderID, receiverID, content, ++globalTimestamp);
        inboxes[rslot].pushBack(msg);

        messageCount[sslot][rslot]++;

        if (graph.areFriends(senderID, receiverID)) {
            int w = computeWeight(senderID, receiverID);
            graph.addEdge(senderID, receiverID, w);
        }

        if (sslot != -1) users[sslot].activityScore += 1;

        cout << "[MSG] " << senderID << " -> " << receiverID
            << ": \"" << content << "\"\n";
        return true;
    }

    void readInbox(int userID) {
        int slot = findUserSlot(userID);
        if (slot == -1) { cout << "[Error] User not found.\n"; return; }
        cout << "\n=== Inbox of User " << userID << " ===\n";
        LinkedList<Message>& inbox = inboxes[slot];
        if (inbox.empty()) { cout << "  No messages.\n"; return; }

        LinkedList<Message>::Node* cur = inbox.head;
        int i = 1;
        while (cur) {
            int ss = findUserSlot(cur->data.senderID);
            cout << "  [" << i++ << "] From: "
                << (ss != -1 ? users[ss].name : "Unknown")
                << " | Time: " << cur->data.timestamp
                << " | \"" << cur->data.content << "\"\n";
            cur = cur->next;
        }
    }

    // news feed
    void createPost(int authorID, const string& content) {
        if (!userExists(authorID)) { cout << "[Error] User not found.\n"; return; }
        Post p(postIDCounter++, authorID, content, ++globalTimestamp);
        posts.push_back(p);

        int slot = findUserSlot(authorID);
        if (slot != -1) {
            users[slot].activityScore += 5;
            undoStacks[slot].push(ActivityEntry(ActivityEntry::POST, authorID, p.postID, content));
        }
        cout << "[POST] User " << authorID << " posted: \"" << content << "\"\n";
    }

    void viewNewsFeed(int userID, int topK = 5) const {
        if (!userExists(userID)) { cout << "[Error] User not found.\n"; return; }
        DynamicArray<int> myFriends = graph.getNeighbors(userID);

        MaxHeap<int> feedHeap(posts.size() + 1);
        for (int i = 0; i < posts.size(); i++) {
            // user + friend's post
            bool include = (posts[i].authorID == userID);
            if (!include)
                for (int j = 0; j < myFriends.size(); j++)
                    if (myFriends[j] == posts[i].authorID) { include = true; break; }
            if (include)
                feedHeap.insert(i, posts[i].feedScore());
        }

        int slot = findUserSlot(userID);
        cout << "\n=== News Feed for " << users[slot].name << " ===\n";
        int shown = 0;
        while (!feedHeap.empty() && shown < topK) {
            int idx = feedHeap.extractMax();
            const Post& p = posts[idx];
            int as = findUserSlot(p.authorID);
            cout << "  [Post #" << p.postID << "] "
                << (as != -1 ? users[as].name : "Unknown")
                << " | Likes: " << p.likes
                << " | Comments: " << p.comments
                << "\n    \"" << p.content << "\"\n";
            shown++;
        }
        if (shown == 0) cout << "  Nothing in feed yet.\n";
    }

    // track activity's
    void likePost(int userID, int postID) {
        int slot = findUserSlot(userID);
        if (slot == -1) { cout << "[Error] User not found.\n"; return; }

        for (int i = 0; i < posts.size(); i++) {
            if (posts[i].postID == postID) {
                posts[i].likes++;
                users[slot].activityScore += 2;
                undoStacks[slot].push(ActivityEntry(ActivityEntry::LIKE, userID, postID));
                cout << "[LIKE] User " << userID
                    << " liked Post #" << postID << "\n";
                return;
            }
        }
        cout << "[Error] Post not found.\n";
    }

    void commentOnPost(int userID, int postID, const string& comment) {
        int slot = findUserSlot(userID);
        if (slot == -1) { cout << "[Error] User not found.\n"; return; }

        for (int i = 0; i < posts.size(); i++) {
            if (posts[i].postID == postID) {
                posts[i].comments++;
                users[slot].activityScore += 3;
                undoStacks[slot].push(ActivityEntry(ActivityEntry::COMMENT, userID, postID, comment));
                cout << "[COMMENT] User " << userID
                    << " on Post #" << postID << ": \"" << comment << "\"\n";
                return;
            }
        }
        cout << "[Error] Post not found.\n";
    }

    void undoLastAction(int userID) {
        int slot = findUserSlot(userID);
        if (slot == -1) { cout << "[Error] User not found.\n"; return; }
        if (undoStacks[slot].empty()) {
            cout << "[Undo] No actions to undo for user " << userID << ".\n"; return;
        }

        ActivityEntry entry = undoStacks[slot].pop();
        switch (entry.type) {
        case ActivityEntry::LIKE:
            for (int i = 0; i < posts.size(); i++)
                if (posts[i].postID == entry.targetID && posts[i].likes > 0) {
                    posts[i].likes--;
                    users[slot].activityScore -= 2;
                    break;
                }
            cout << "[Undo] Removed like on Post #" << entry.targetID << "\n";
            break;
        case ActivityEntry::COMMENT:
            for (int i = 0; i < posts.size(); i++)
                if (posts[i].postID == entry.targetID && posts[i].comments > 0) {
                    posts[i].comments--;
                    users[slot].activityScore -= 3;
                    break;
                }
            cout << "[Undo] Removed comment on Post #" << entry.targetID << "\n";
            break;
        case ActivityEntry::POST:
            for (int i = 0; i < posts.size(); i++)
                if (posts[i].postID == entry.targetID) {
                    posts.remove(i);
                    users[slot].activityScore -= 5;
                    break;
                }
            cout << "[Undo] Removed post #" << entry.targetID << "\n";
            break;
        case ActivityEntry::FRIEND_ADD:
            graph.removeEdge(entry.userID, entry.targetID);
            cout << "[Undo] Removed friendship: "
                << entry.userID << " <-> " << entry.targetID << "\n";
            break;
        case ActivityEntry::FRIEND_REMOVE:
        {
            int w = computeWeight(entry.userID, entry.targetID);
            graph.addEdge(entry.userID, entry.targetID, w);
            cout << "[Undo] Restored friendship: "
                << entry.userID << " <-> " << entry.targetID << "\n";
        }
        break;
        }
    }

    // detect community
    void detectAndDisplayCommunities() const {
        DynamicArray<DynamicArray<int>> communities = graph.detectCommunities();
        cout << "\n=== Community Detection ===\n";
        cout << "  Found " << communities.size() << " community/communities.\n\n";
        for (int i = 0; i < communities.size(); i++) {
            cout << "  Community " << (i + 1) << " (" << communities[i].size() << " members): ";
            for (int j = 0; j < communities[i].size(); j++) {
                int s = findUserSlot(communities[i][j]);
                cout << (s != -1 ? users[s].name : "?")
                    << " (ID:" << communities[i][j] << ")";
                if (j < communities[i].size() - 1) cout << ", ";
            }
            cout << "\n";
        }
    }

    //match on interest based
    void matchByInterest(const string& interest) const {
        cout << "\n=== Users Interested in '" << interest << "' ===\n";
        bool found = false;
        for (int i = 0; i < userCount; i++) {
            if (users[i].interests.contains(interest)) {
                cout << "  -> " << users[i].name << " (ID:" << users[i].userID << ")\n";
                found = true;
            }
        }
        if (!found) cout << "  No users found with this interest.\n";
    }

    void suggestSimilarUsers(int userID, int topK = 5) const {
        int slot = findUserSlot(userID);
        if (slot == -1) { cout << "[Error] User not found.\n"; return; }

        MaxHeap<int> heap(userCount);
        for (int i = 0; i < userCount; i++) {
            if (users[i].userID == userID) continue;
            int shared = users[slot].commonInterests(users[i]);
            if (shared > 0) heap.insert(users[i].userID, shared);
        }

        cout << "\n=== Interest-Based Matches for " << users[slot].name << " ===\n";
        int shown = 0;
        while (!heap.empty() && shown < topK) {
            int cid = heap.extractMax();
            int cs = findUserSlot(cid);
            int shared = users[slot].commonInterests(users[cs]);
            cout << "  " << (shown + 1) << ". " << users[cs].name
                << " (ID:" << cid << ") | Shared Interests: " << shared << "\n";
            shown++;
        }
        if (shown == 0) cout << "  No matches found.\n";
    }

    // rank user by activity
    void rankUsers() const {
        cout << "\n=== User Ranking by Activity ===\n";
        MaxHeap<int> heap(userCount + 1);
        for (int i = 0; i < userCount; i++)
            heap.insert(users[i].userID, users[i].activityScore);

        int rank = 1;
        while (!heap.empty()) {
            int uid = heap.extractMax();
            int slot = findUserSlot(uid);
            cout << "  #" << rank++ << " | " << users[slot].name
                << " (ID:" << uid << ") | Activity Score: "
                << users[slot].activityScore << "\n";
        }
    }


    void displayUser(int userID) const {
        int slot = findUserSlot(userID);
        if (slot == -1) { cout << "[Error] User not found.\n"; return; }
        cout << "\n=== User Profile ===\n";
        users[slot].display();
    }

    void displayAllUsers() const {
        cout << "\n=== All Users (" << userCount << ") ===\n";
        for (int i = 0; i < userCount; i++) {
            users[i].display();
            cout << "\n";
        }
    }

    void setOnlineStatus(int userID, bool online) {
        int slot = findUserSlot(userID);
        if (slot != -1) users[slot].isOnline = online;
    }

    void displayGraph() const { graph.displayGraph(); }
  
    int getUserCount() const { return userCount; }

    // Getting posts for UI
    const DynamicArray<Post>& getPosts() const { return posts; }
    
    const User& getUser(int index) const {
        return users[index];
    }
    
    int getUserSlot(int userID) const {
        return findUserSlot(userID);
    }

    const LinkedList<Message>& getInbox(int userID) const {
        static LinkedList<Message> emptyList;
        int slot = findUserSlot(userID);
        if (slot != -1) return inboxes[slot];
        return emptyList;
    }

    const Graph& getGraph() const {
        return graph;
    }
};

#endif