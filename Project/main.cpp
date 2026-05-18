// Tawassul AKbar
// Daniyal Ali
// Ibrahim Ahmad
#include <limits>
#include "social_network.h"

void printLine(char c = '=', int len = 55)
{
    for (int i = 0; i < len; i++)
        cout << c;
    cout << "\n";
}
// main menu
void printMenu()
{
    printLine();
    cout << "UChat Networking System\n";
    printLine();
    cout << "  [--USER--]\n";
    cout << "   1. Add User\n";
    cout << "   2. Remove User\n";
    cout << "   3. Add Interest to User\n";
    cout << "   4. Display User Profile\n";
    cout << "   5. Display All Users\n";
    cout << "  [--FRIENDSHIP--]\n";
    cout << "   6. Add Friendship\n";
    cout << "   7. Remove Friendship\n";
    cout << "   8. Display Friends of User\n";
    cout << "   9. Show Network Graph\n";
    cout << "  [--RECOMMENDATIONs--]\n";
    cout << "  10. Friend Recommendations\n";
    cout << "  11. Find Strongest Connection Path\n";
    cout << "  [--MESSAGe--]\n";
    cout << "  12. Send Message\n";
    cout << "  13. Read Inbox\n";
    cout << "  [--FEED--]\n";
    cout << "  14. Create Post\n";
    cout << "  15. View News Feed\n";
    cout << "  16. Like a Post\n";
    cout << "  17. Comment on a Post\n";
    cout << "  [--ACTIVITY--]\n";
    cout << "  18. Undo Last Action\n";
    cout << "  19. Rank Users by Activity\n";
    cout << "  [COMMUNITIES & INTERESTS]\n";
    cout << "  20. Detect Communities\n";
    cout << "  21. Search Users by Interest\n";
    cout << "  22. Interest-Based User Matching\n";
    cout << "  [--STATUS--]\n";
    cout << "  23. Set Online/Offline Status\n";
    cout << "  [--DEMO--]\n";
    cout << "  24. Load Demo Data\n";
    cout << "   0. Exit\n";
    printLine();
    cout << "  Choice: ";
}

string readLine(const string& prompt)
{
    cout << prompt;
    string s;
    if (cin.peek() == '\n')
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    getline(cin, s);
    return s;
}

string readWord(const string& prompt)
{
    cout << prompt;
    string s;
    cin >> s;
    return s;
}

int readInt(const string& prompt)
{
    cout << prompt;
    int v;
    cin >> v;
    return v;
}

// demo data
void loadDemo(SocialNetwork& sn)
{
    cout << "\n[DEMO] Loading sample network...\n";

    // Add users
    sn.addUser(101, "Alice", 22);
    sn.addUser(102, "Bob", 25);
    sn.addUser(103, "Carol", 23);
    sn.addUser(104, "David", 28);
    sn.addUser(105, "Eve", 21);
    sn.addUser(106, "Frank", 30);
    sn.addUser(107, "Grace", 24);

    // Add interests
    sn.addInterestToUser(101, "Music");
    sn.addInterestToUser(101, "Travel");
    sn.addInterestToUser(101, "Reading");

    sn.addInterestToUser(102, "Music");
    sn.addInterestToUser(102, "Gaming");
    sn.addInterestToUser(102, "Travel");

    sn.addInterestToUser(103, "Cooking");
    sn.addInterestToUser(103, "Reading");
    sn.addInterestToUser(103, "Travel");

    sn.addInterestToUser(104, "Gaming");
    sn.addInterestToUser(104, "Sports");

    sn.addInterestToUser(105, "Music");
    sn.addInterestToUser(105, "Cooking");

    sn.addInterestToUser(106, "Sports");
    sn.addInterestToUser(106, "Coding");

    sn.addInterestToUser(107, "Reading");
    sn.addInterestToUser(107, "Coding");
    sn.addInterestToUser(107, "Music");

    // Friendships
    sn.addFriendship(101, 102); // Alice - Bob  (Music, Travel)
    sn.addFriendship(101, 103); // Alice - Carol (Reading, Travel)
    sn.addFriendship(102, 104); // Bob - David  (Gaming)
    sn.addFriendship(103, 105); // Carol - Eve  (Cooking)
    sn.addFriendship(105, 102); // Eve - Bob    (Music)
    sn.addFriendship(106, 107); // Frank - Grace (Sports/Coding overlap)
    sn.addFriendship(104, 106); // David - Frank (Sports)

    // Some messages (to increase weights)
    sn.sendMessage(101, 102, "Hey Bob, how are you?");
    sn.sendMessage(102, 101, "Doing great Alice!");
    sn.sendMessage(103, 101, "Alice, let's plan a trip!");

    // Posts
    sn.createPost(101, "Just got back from Paris! Amazing city.");
    sn.createPost(102, "Finished Dark Souls. What a game!");
    sn.createPost(103, "Tried a new pasta recipe today.");
    sn.createPost(104, "Game night with the boys!");
    sn.createPost(107, "Deployed my first React app!");

    // Likes and comments
    sn.likePost(102, 1);
    sn.likePost(103, 1);
    sn.commentOnPost(102, 1, "Glad you enjoyed Paris!");
    sn.likePost(101, 2);
    sn.likePost(105, 3);
    sn.commentOnPost(105, 3, "Yum! Share the recipe?");
    sn.likePost(106, 5);
    sn.commentOnPost(107, 4, "Fun times!");

    cout << "\n Network loaded successfully!\n";
    printLine('-', 55);
}

int main()
{
    SocialNetwork sn;
    int choice;

    cout << "\n";
    printLine('*', 55);
    cout << "  Welcome to the Advanced Social Network System\n";
    printLine('*', 55);

    do
    {
        printMenu();
        cin >> choice;

        switch (choice)
        {

        case 1:
        {
            int id = readInt("  Enter User ID: ");
            string name = readLine("  Enter Name: ");
            int age = readInt("  Enter Age: ");
            sn.addUser(id, name, age);
            break;
        }

        case 2:
        {
            int id = readInt("  Enter User ID to remove: ");
            sn.removeUser(id);
            break;
        }

        case 3:
        {
            int id = readInt("  Enter User ID: ");
            string interest = readWord("  Enter Interest: ");
            sn.addInterestToUser(id, interest);
            break;
        }

        case 4:
        {
            int id = readInt("  Enter User ID: ");
            sn.displayUser(id);
            break;
        }

        case 5:
            sn.displayAllUsers();
            break;

        case 6:
        {
            int u = readInt("  Enter User ID 1: ");
            int v = readInt("  Enter User ID 2: ");
            sn.addFriendship(u, v);
            break;
        }

        case 7:
        {
            int u = readInt("  Enter User ID 1: ");
            int v = readInt("  Enter User ID 2: ");
            sn.removeFriendship(u, v);
            break;
        }

        case 8:
        {
            int id = readInt("  Enter User ID: ");
            sn.displayFriends(id);
            break;
        }

        case 9:
            sn.displayGraph();
            break;

        case 10:
        {
            int id = readInt("  Enter User ID: ");
            int k = readInt("  How many recommendations? ");
            sn.recommendFriends(id, k);
            break;
        }

        case 11:
        {
            int s = readInt("  Enter Source User ID: ");
            int d = readInt("  Enter Destination User ID: ");
            sn.findStrongestPath(s, d);
            break;
        }

        case 12:
        {
            int s = readInt("  Enter Sender User ID: ");
            int r = readInt("  Enter Receiver User ID: ");
            string msg = readLine("  Enter Message: ");
            sn.sendMessage(s, r, msg);
            break;
        }

        case 13:
        {
            int id = readInt("  Enter User ID to read inbox: ");
            sn.readInbox(id);
            break;
        }

        case 14:
        {
            int id = readInt("  Enter Author User ID: ");
            string content = readLine("  Enter Post Content: ");
            sn.createPost(id, content);
            break;
        }

        case 15:
        {
            int id = readInt("  Enter User ID: ");
            int k = readInt("  How many posts to show? ");
            sn.viewNewsFeed(id, k);
            break;
        }

        case 16:
        {
            int uid = readInt("  Enter User ID: ");
            int pid = readInt("  Enter Post ID: ");
            sn.likePost(uid, pid);
            break;
        }

        case 17:
        {
            int uid = readInt("  Enter User ID: ");
            int pid = readInt("  Enter Post ID: ");
            string comment = readLine("  Enter Comment: ");
            sn.commentOnPost(uid, pid, comment);
            break;
        }

        case 18:
        {
            int id = readInt("  Enter User ID to undo last action: ");
            sn.undoLastAction(id);
            break;
        }

        case 19:
            sn.rankUsers();
            break;

        case 20:
            sn.detectAndDisplayCommunities();
            break;

        case 21:
        {
            string interest = readWord("  Enter Interest to search: ");
            sn.matchByInterest(interest);
            break;
        }

        case 22:
        {
            int id = readInt("  Enter User ID: ");
            int k = readInt("  How many matches? ");
            sn.suggestSimilarUsers(id, k);
            break;
        }

        case 23:
        {
            int id = readInt("  Enter User ID: ");
            int s = readInt("  Set Online (1) or Offline (0): ");
            sn.setOnlineStatus(id, s == 1);
            cout << "  Status updated.\n";
            break;
        }

        case 24:
            loadDemo(sn);
            break;

        case 0:
            cout << "\n Thank You for using our system! \n\n";
            break;

        default:
            cout << "  Invalid option. Try again.\n";
        }

        if (choice != 0)
        {
            cout << "\n  Press Enter to continue...";
            cin.ignore();
            cin.get();
            cout << "\n";
        }

    } while (choice != 0);

    return 0;
}