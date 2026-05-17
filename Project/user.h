#ifndef USER_H
#define USER_H

#include "structures.h"
using namespace std;

// user profile
struct User
{
    int userID;
    string name;
    int age;
    DynamicArray<string> interests;
    int activityScore;
    bool isOnline;

    User() : userID(-1), age(0), activityScore(0), isOnline(false) {}

    User(int id, const string& n, int a)
        : userID(id), name(n), age(a), activityScore(0), isOnline(true) {}

    void addInterest(const string& interest)
    {
        if (!interests.contains(interest))
            interests.push_back(interest);
    }

    int commonInterests(const User& other) const
    {
        int count = 0;
        for (int i = 0; i < interests.size(); i++)
            for (int j = 0; j < other.interests.size(); j++)
                if (interests[i] == other.interests[j])
                    count++;
        return count;
    }

    void display() const
    {
        cout << "  ID: " << userID
            << " | Name: " << name
            << " | Age: " << age
            << " | Activity: " << activityScore
            << " | Status: " << (isOnline ? "Online" : "Offline")
            << "\n  Interests: ";
        for (int i = 0; i < interests.size(); i++)
        {
            cout << interests[i];
            if (i < interests.size() - 1)
                cout << ", ";
        }
        cout << endl;
    }
};

// message from user to receiver using id's
struct Message
{
    int senderID;
    int receiverID;
    string content;
    int timestamp;

    Message() : senderID(-1), receiverID(-1), timestamp(0) {}
    Message(int s, int r, const string& c, int t)
        : senderID(s), receiverID(r), content(c), timestamp(t)
    {
    }
};

// post for certain user
struct Post
{
    int postID;
    int authorID;
    string content;
    int timestamp;
    int likes;
    int comments;

    Post() : postID(-1), authorID(-1), timestamp(0), likes(0), comments(0) {}
    Post(int pid, int aid, const string& c, int t)
        : postID(pid), authorID(aid), content(c), timestamp(t), likes(0), comments(0)
    {
    }

    int popularity() const { return likes * 2 + comments * 3; }
    int feedScore() const { return timestamp + popularity(); }
};

// activity log
struct ActivityEntry
{
    enum Type
    {
        LIKE,
        COMMENT,
        POST,
        FRIEND_ADD,
        FRIEND_REMOVE
    };
    Type type;
    int userID;
    int targetID; // postID or friendID
    string detail;

    ActivityEntry() : type(LIKE), userID(-1), targetID(-1) {}
    ActivityEntry(Type t, int uid, int tid, const string& d = "")
        : type(t), userID(uid), targetID(tid), detail(d)
    {
    }
};

#endif