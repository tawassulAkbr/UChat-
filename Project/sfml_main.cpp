// SFML Main Entry Point
#include <SFML/Graphics.hpp>
#include <iostream>
#include <string>
#include "structures.h"
#include "user.h"
#include "graph.h"
#include "social_network.h"

// Helper to check if a point is inside a rect
bool isHover(sf::FloatRect bounds, sf::Vector2i mousePos) {
    return bounds.contains((float)mousePos.x, (float)mousePos.y);
}

// A simple dialog state for user input
enum DialogState { NONE, ADD_USER, REMOVE_USER, CREATE_POST, ADD_FRIEND, REMOVE_FRIEND, SEARCH_USER, PROFILE_PROMPT, MESSAGES_PROMPT, SEND_MESSAGE, LIKE_POST, COMMENT_POST, TOGGLE_STATUS, LIKE_POST_DIRECT, COMMENT_POST_DIRECT };
enum ViewMode { VIEW_HOME, VIEW_PROFILE, VIEW_MESSAGES, VIEW_GRAPH };

int main()
{
    // The window (1200x800 for Instagram desktop layout)
    sf::RenderWindow window(sf::VideoMode(1200, 800), "UChat - Social Media");

    // Instagram-like layout constants
    const float SIDEBAR_WIDTH = 250.0f;
    const float FOOTER_HEIGHT = 60.0f;

    SocialNetwork sn;
    
    sf::Font font;
    bool hasFont = font.loadFromFile("C:/Windows/Fonts/arial.ttf");
    if (!hasFont) {
        std::cout << "Warning: Arial not found at C:/Windows/Fonts/arial.ttf. Text will not render!" << std::endl;
    }

    // Scroll offset
    float scrollY = 0;

    DialogState currentDialog = NONE;
    ViewMode currentView = VIEW_HOME;
    int viewUserID = -1; // Specific view target ID

    std::string inputText = "";
    std::string dialogPrompt = "";
    int step = 0; // multi-step input
    // buffers for multi-step data
    int t_id = 0;
    std::string t_name = "";
    int t_age = 0;
    int t_id2 = 0; // secondary id buffer
    int nextAutoId = 1; // Automatically generate IDs starting at 1 (max 999)

    std::vector<std::string> sideMenu = {
        "Home", "Search", "Profile", "Messages",
        "Add User", "Remove User", "Add Friend", "Remove Friend",
        "Create Post", "Send Message", "View Graph"
    };

    std::vector<std::string> footerMenu = {
        "Feed", "Notifications(Messages)", "Create Post"
    };

    // Main Loop
    while (window.isOpen())
    {
        sf::Vector2i mousePos = sf::Mouse::getPosition(window);
        sf::Event event;
        while (window.pollEvent(event))
        {
            if (event.type == sf::Event::Closed)
                window.close();

            if (event.type == sf::Event::KeyPressed && currentDialog != NONE) {
                if (event.key.code == sf::Keyboard::Escape) {
                    currentDialog = NONE;
                    step = 0;
                    inputText = "";
                }
            }
            
            // Text Input Handling
            if (currentDialog != NONE && event.type == sf::Event::TextEntered) {
                if (event.text.unicode == 8 && inputText.length() > 0) { // Backspace
                    inputText.pop_back();
                } 
                else if (event.text.unicode == 13) { // Enter
                    if (currentDialog == ADD_USER) {
                        if (step == 0) {
                            t_name = inputText;
                            step++; dialogPrompt = "Enter Age:"; inputText = "";
                        } else if (step == 1) {
                            try { t_age = std::stoi(inputText); } catch(...) { t_age = 18; }
                            step++; dialogPrompt = "Enter Interests (comma separated):"; inputText = "";
                        } else if (step == 2) {
                            t_id = nextAutoId++;
                            sn.addUser(t_id, t_name, t_age);

                            // Parse interests
                            std::string ints = inputText;
                            size_t pos = 0;
                            while ((pos = ints.find(",")) != std::string::npos) {
                                std::string i = ints.substr(0, pos);
                                if (i.length() > 0 && i[0] == ' ') i = i.substr(1);
                                sn.addInterestToUser(t_id, i);
                                ints.erase(0, pos + 1);
                            }
                            if (ints.length() > 0) {
                                if (ints[0] == ' ') ints = ints.substr(1);
                                sn.addInterestToUser(t_id, ints);
                            }

                            step++; dialogPrompt = "Create a post now? (Type post or leave blank):"; inputText = "";
                        } else {
                            if (inputText.length() > 0) {
                                sn.createPost(t_id, inputText);
                            }
                            currentDialog = NONE;
                            // Make them the active view user so we can see their profile/recommendations
                            viewUserID = t_id;
                            currentView = VIEW_PROFILE;
                        }
                    }
                    else if (currentDialog == REMOVE_USER) {
                        try { t_id = std::stoi(inputText); } catch(...) { t_id = 0; }
                        sn.removeUser(t_id);
                        currentDialog = NONE;
                    }
                    else if (currentDialog == ADD_FRIEND) {
                        if (step == 0) {
                            try { t_id = std::stoi(inputText); } catch(...) { t_id = 0; }
                            step++; dialogPrompt = "Enter Target User ID:"; inputText = "";
                        } else {
                            int t_id2 = 0;
                            try { t_id2 = std::stoi(inputText); } catch(...) { t_id2 = 0; }
                            sn.addFriendship(t_id, t_id2);
                            currentDialog = NONE;
                        }
                    }
                    else if (currentDialog == REMOVE_FRIEND) {
                        if (step == 0) {
                            try { t_id = std::stoi(inputText); } catch(...) { t_id = 0; }
                            step++; dialogPrompt = "Enter Target User ID:"; inputText = "";
                        } else {
                            int t_id2 = 0;
                            try { t_id2 = std::stoi(inputText); } catch(...) { t_id2 = 0; }
                            sn.removeFriendship(t_id, t_id2);
                            currentDialog = NONE;
                        }
                    }
                    else if (currentDialog == CREATE_POST) {
                        if (step == 0) {
                            try { t_id = std::stoi(inputText); } catch(...) { t_id = 0; }
                            step++; dialogPrompt = "Enter Post Content:"; inputText = "";
                        } else {
                            sn.createPost(t_id, inputText);
                            currentDialog = NONE;
                        }
                    }
                    else if (currentDialog == SEARCH_USER || currentDialog == PROFILE_PROMPT) {
                        try { t_id = std::stoi(inputText); } catch(...) { t_id = -1; }
                        viewUserID = t_id;
                        currentView = VIEW_PROFILE;
                        currentDialog = NONE;
                    }
                    else if (currentDialog == MESSAGES_PROMPT) {
                        try { t_id = std::stoi(inputText); } catch(...) { t_id = -1; }
                        viewUserID = t_id;
                        currentView = VIEW_MESSAGES;
                        currentDialog = NONE;
                    }
                    else if (currentDialog == SEND_MESSAGE) {
                        if (step == 0) {
                            try { t_id = std::stoi(inputText); } catch(...) { t_id = 0; }
                            step++; dialogPrompt = "Enter Receiver ID:"; inputText = "";
                        } else if (step == 1) {
                            try { t_id2 = std::stoi(inputText); } catch(...) { t_id2 = 0; }
                            step++; dialogPrompt = "Enter Message:"; inputText = "";
                        } else {
                            sn.sendMessage(t_id, t_id2, inputText);
                            currentDialog = NONE;
                            viewUserID = t_id2;
                            currentView = VIEW_MESSAGES;
                        }
                    }
                    else if (currentDialog == TOGGLE_STATUS) {
                        if (step == 0) {
                            try { t_id = std::stoi(inputText); } catch(...) { t_id = 0; }
                            step++; dialogPrompt = "Enter 1 for Online, 0 for Offline:"; inputText = "";
                        } else {
                            int s = 0;
                            try { s = std::stoi(inputText); } catch(...) { s = 1; }
                            sn.setOnlineStatus(t_id, s == 1);
                            currentDialog = NONE;
                            viewUserID = t_id;
                            currentView = VIEW_PROFILE;
                        }
                    }
                    else if (currentDialog == LIKE_POST_DIRECT) {
                        try { t_id = std::stoi(inputText); } catch(...) { t_id = 0; }
                        sn.likePost(t_id, t_id2); // t_id2 set directly by button click
                        currentDialog = NONE;
                        currentView = VIEW_HOME;
                    }
                    else if (currentDialog == COMMENT_POST_DIRECT) {
                        if (step == 0) {
                            try { t_id = std::stoi(inputText); } catch(...) { t_id = 0; }
                            step++; dialogPrompt = "Enter Comment:"; inputText = "";
                        } else {
                            sn.commentOnPost(t_id, t_id2, inputText); // t_id2 set directly by button click
                            currentDialog = NONE;
                            currentView = VIEW_HOME;
                        }
                    }
                }
                else if (event.text.unicode >= 32 && event.text.unicode < 127) {
                    inputText += static_cast<char>(event.text.unicode);
                }
            }

            // Click Handling
            if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
                float myY = 100;
                for (int i = 0; i < sideMenu.size(); ++i) {
                    sf::FloatRect btnBounds(20, myY, 200, 30);
                    if (isHover(btnBounds, mousePos)) {
                        if (currentDialog != NONE) {
                            currentDialog = NONE; step = 0; inputText = "";
                        }
                        if (sideMenu[i] == "Add User") {
                            currentDialog = ADD_USER; step = 0; dialogPrompt = "Enter Name:"; inputText = "";
                        }
                        else if (sideMenu[i] == "Remove User") {
                            currentDialog = REMOVE_USER; step = 0; dialogPrompt = "Enter User ID to remove:"; inputText = "";
                        }
                        else if (sideMenu[i] == "Add Friend") {
                            currentDialog = ADD_FRIEND; step = 0; dialogPrompt = "Enter First User ID:"; inputText = "";
                        }
                        else if (sideMenu[i] == "Remove Friend") {
                            currentDialog = REMOVE_FRIEND; step = 0; dialogPrompt = "Enter First User ID:"; inputText = "";
                        }
                        else if (sideMenu[i] == "Create Post") {
                            currentDialog = CREATE_POST; step = 0; dialogPrompt = "Enter Author ID:"; inputText = "";
                        }
                        else if (sideMenu[i] == "Search") {
                            currentDialog = SEARCH_USER; step = 0; dialogPrompt = "Search (Enter User ID):"; inputText = "";
                        }
                        else if (sideMenu[i] == "Profile") {
                            currentDialog = PROFILE_PROMPT; step = 0; dialogPrompt = "View Profile (Enter User ID):"; inputText = "";
                        }
                        else if (sideMenu[i] == "Messages") {
                            currentDialog = MESSAGES_PROMPT; step = 0; dialogPrompt = "View Messages (Enter User ID):"; inputText = "";
                        }
                        else if (sideMenu[i] == "Send Message") {
                            currentDialog = SEND_MESSAGE; step = 0; dialogPrompt = "Enter Sender ID:"; inputText = "";
                        }
                        else if (sideMenu[i] == "Home" || sideMenu[i] == "View Feed") {
                            currentView = VIEW_HOME; scrollY = 0;
                        }
                        else if (sideMenu[i] == "View Graph") {
                            currentView = VIEW_GRAPH; scrollY = 0;
                        }
                    }
                    myY += 45;
                }

                // Check top right toggle status
                sf::FloatRect topRtBounds(1050, 15, 130, 30);
                if (isHover(topRtBounds, mousePos)) {
                    if (currentDialog != NONE) {
                        currentDialog = NONE; step = 0; inputText = "";
                    }
                    currentDialog = TOGGLE_STATUS; step = 0; dialogPrompt = "Enter User ID:"; inputText = "";
                }

                // Check footer menu
                float fx = SIDEBAR_WIDTH + 30;
                for (int i = 0; i < footerMenu.size(); ++i) {
                    sf::FloatRect ftBounds(fx, 800 - 45, 160, 30);
                    if (isHover(ftBounds, mousePos)) {
                        if (currentDialog != NONE) {
                            currentDialog = NONE; step = 0; inputText = "";
                        }
                        if (footerMenu[i] == "Feed") {
                            currentView = VIEW_HOME; scrollY = 0;
                        }
                        else if (footerMenu[i] == "Notifications(Messages)") {
                            currentDialog = MESSAGES_PROMPT; step = 0; dialogPrompt = "View Messages (Enter User ID):"; inputText = "";
                        }
                        else if (footerMenu[i] == "Create Post") {
                            currentDialog = CREATE_POST; step = 0; dialogPrompt = "Enter Author ID:"; inputText = "";
                        }
                    }
                    fx += 180;
                }

                // Check feed post clicks for Like / Comment overrides
                if (currentView == VIEW_HOME && currentDialog == NONE) {
                    float cx = SIDEBAR_WIDTH + 80;
                    float py = 50 + scrollY;
                    const auto& posts = sn.getPosts();
                    for (int i = 0; i < posts.size(); i++) {
                        sf::FloatRect likeBounds(cx + 15, py + 370, 60, 25);
                        sf::FloatRect commentBounds(cx + 85, py + 370, 80, 25);

                        if (isHover(likeBounds, mousePos)) {
                            t_id2 = posts[i].postID; 
                            currentDialog = LIKE_POST_DIRECT; 
                            step = 0; dialogPrompt = "Enter Your User ID to Like:"; inputText = "";
                        }
                        else if (isHover(commentBounds, mousePos)) {
                            t_id2 = posts[i].postID; 
                            currentDialog = COMMENT_POST_DIRECT; 
                            step = 0; dialogPrompt = "Enter Your User ID to Comment:"; inputText = "";
                        }
                        py += 430;
                    }
                }
            }

            // Basic scrolling
            if (event.type == sf::Event::MouseWheelScrolled && currentDialog == NONE)
            {
                scrollY += event.mouseWheelScroll.delta * 20;
                if (scrollY > 0) scrollY = 0;
            }
        }

        // Render Background
        window.clear(sf::Color(250, 250, 250)); // Instagram very light grey

        // Left Sidebar (Instagram style)
        sf::RectangleShape sidebar(sf::Vector2f(SIDEBAR_WIDTH, 800));
        sidebar.setFillColor(sf::Color::White);
        sidebar.setOutlineColor(sf::Color(219, 219, 219));
        sidebar.setOutlineThickness(1);
        window.draw(sidebar);

        if (hasFont) {
            // Logo
            sf::Text logo;
            logo.setFont(font);
            logo.setString("UChat");
            logo.setCharacterSize(28);
            logo.setStyle(sf::Text::Italic | sf::Text::Bold);
            logo.setFillColor(sf::Color::Black);
            logo.setPosition(25, 30);
            window.draw(logo);

            // Side Menu Items
            float yPos = 100;
            for (int i = 0; i < sideMenu.size(); i++) {
                sf::FloatRect bounds(20, yPos, 200, 30);
                bool isActive = (sideMenu[i] == "Home" && currentView == VIEW_HOME)
                    || (sideMenu[i] == "Profile" && currentView == VIEW_PROFILE)
                    || (sideMenu[i] == "Messages" && currentView == VIEW_MESSAGES)
                    || (sideMenu[i] == "View Graph" && currentView == VIEW_GRAPH);
                bool isHot = isHover(bounds, mousePos);

                if (isActive || isHot) {
                    sf::RectangleShape bg(sf::Vector2f(210, 32));
                    bg.setPosition(15, yPos - 2);
                    bg.setFillColor(isActive ? sf::Color(235, 235, 235) : sf::Color(245, 245, 245));
                    window.draw(bg);
                }

                sf::Text mText;
                mText.setFont(font);
                mText.setString(sideMenu[i]);
                mText.setCharacterSize(18);
                mText.setStyle(isActive ? sf::Text::Bold : sf::Text::Regular);
                mText.setFillColor(isHot ? sf::Color(80, 80, 80) : sf::Color(38, 38, 38));
                mText.setPosition(25, yPos);
                window.draw(mText);
                yPos += 45;
            }
        }

        // Footer
        sf::RectangleShape footer(sf::Vector2f(1200 - SIDEBAR_WIDTH, FOOTER_HEIGHT));
        footer.setPosition(SIDEBAR_WIDTH, 800 - FOOTER_HEIGHT);
        footer.setFillColor(sf::Color(250, 250, 250));
        window.draw(footer);

        if (hasFont) {
            float fx = SIDEBAR_WIDTH + 30;
            for (const auto& fmt : footerMenu) {
                sf::Text ft;
                ft.setFont(font);
                ft.setString(fmt);
                ft.setCharacterSize(14);
                sf::FloatRect ftBounds(fx, 800 - 45, 160, 30);
                bool isActive = (fmt == "Feed" && currentView == VIEW_HOME)
                    || (fmt == "Notifications(Messages)" && currentView == VIEW_MESSAGES);
                bool isHot = isHover(ftBounds, mousePos);

                if (isActive || isHot) {
                    sf::RectangleShape ftBg(sf::Vector2f(160, 30));
                    ftBg.setPosition(fx, 800 - 45);
                    ftBg.setFillColor(isActive ? sf::Color(235, 235, 235) : sf::Color(245, 245, 245));
                    window.draw(ftBg);
                }

                ft.setStyle(isActive ? sf::Text::Bold : sf::Text::Regular);
                ft.setFillColor(isHot ? sf::Color(0, 0, 0) : sf::Color(115, 115, 115));
                ft.setPosition(fx, 800 - 40);
                window.draw(ft);
                fx += 180;
            }
        }

        if (currentDialog != NONE) {
            // Draw modal / dialog
            sf::RectangleShape modal(sf::Vector2f(600, 200));
            modal.setPosition(400, 300);
            modal.setFillColor(sf::Color::White);
            modal.setOutlineColor(sf::Color(200, 200, 200));
            modal.setOutlineThickness(1);
            window.draw(modal);

            if (hasFont) {
                sf::Text promptTxt;
                promptTxt.setFont(font);
                promptTxt.setString(dialogPrompt);
                promptTxt.setCharacterSize(18);
                promptTxt.setFillColor(sf::Color::Black);
                promptTxt.setPosition(420, 320);
                window.draw(promptTxt);

                sf::RectangleShape inputBox(sf::Vector2f(560, 40));
                inputBox.setPosition(420, 360);
                inputBox.setFillColor(sf::Color(250, 250, 250));
                inputBox.setOutlineColor(sf::Color(219, 219, 219));
                inputBox.setOutlineThickness(1);
                window.draw(inputBox);

                sf::Text typedTxt;
                typedTxt.setFont(font);
                typedTxt.setString(inputText + "_"); // cursor
                typedTxt.setCharacterSize(18);
                typedTxt.setFillColor(sf::Color::Black);
                typedTxt.setPosition(430, 370);
                window.draw(typedTxt);

                sf::Text hintTxt;
                hintTxt.setFont(font);
                hintTxt.setString("Press Enter to continue...");
                hintTxt.setCharacterSize(14);
                hintTxt.setFillColor(sf::Color(150, 150, 150));
                hintTxt.setPosition(420, 420);
                window.draw(hintTxt);
            }
        } else {
            // Background depending on view
            float contentX = SIDEBAR_WIDTH + 80;

            if (currentView == VIEW_HOME) {
                // Draw Feed Data
                const auto& posts = sn.getPosts();
                float yOffset = 50 + scrollY;
                
                if (posts.size() == 0 && hasFont) {
                    sf::Text emptyTxt;
                    emptyTxt.setFont(font);
                    emptyTxt.setString("No posts yet. Add users to interact.");
                    emptyTxt.setCharacterSize(24);
                    emptyTxt.setFillColor(sf::Color(150, 150, 150));
                    emptyTxt.setPosition(contentX, 100);
                    window.draw(emptyTxt);
                }
                
                for (int i = 0; i < posts.size(); i++)
                {
                    const Post& p = posts[i];
                    
                    sf::RectangleShape postBox(sf::Vector2f(470, 400)); // Instagram square proportion 
                    postBox.setPosition(contentX, yOffset);
                    postBox.setFillColor(sf::Color::White);
                    postBox.setOutlineColor(sf::Color(219, 219, 219)); // Instagram border
                    postBox.setOutlineThickness(1);
                    window.draw(postBox);

                    if (hasFont) {
                        // Profile Header
                        int authorSlot = sn.getUserSlot(p.authorID);
                        std::string authorName = (authorSlot != -1) ? sn.getUser(authorSlot).name : "Unknown_User";
                        
                        sf::CircleShape pfp(16);
                        pfp.setPosition(contentX + 15, yOffset + 15);
                        pfp.setFillColor(sf::Color(200, 200, 200));
                        window.draw(pfp);

                        sf::Text authorText;
                        authorText.setFont(font);
                        authorText.setString(authorName + "  (Post #" + std::to_string(p.postID) + ")");
                        authorText.setCharacterSize(14);
                        authorText.setStyle(sf::Text::Bold);
                        authorText.setFillColor(sf::Color(38, 38, 38));
                        authorText.setPosition(contentX + 55, yOffset + 22);
                        window.draw(authorText);

                        // Divider
                        sf::RectangleShape divider(sf::Vector2f(470, 1));
                        divider.setFillColor(sf::Color(239, 239, 239));
                        divider.setPosition(contentX, yOffset + 60);
                        window.draw(divider);
                        
                        // Image Placeholder (Instagram has big images)
                        sf::RectangleShape imageArea(sf::Vector2f(470, 250));
                        imageArea.setPosition(contentX, yOffset + 61);
                        imageArea.setFillColor(sf::Color(245, 245, 245));
                        window.draw(imageArea);

                        // Content Caption
                        sf::Text contentText;
                        contentText.setFont(font);
                        contentText.setString(authorName + " " + p.content); // Instagram caption style (Name bold, usually, but flat here)
                        contentText.setCharacterSize(14);
                        contentText.setFillColor(sf::Color(38, 38, 38));
                        contentText.setPosition(contentX + 15, yOffset + 325);
                        window.draw(contentText);

                        // Likes
                        sf::Text statsText;
                        statsText.setFont(font);
                        statsText.setStyle(sf::Text::Bold);
                        statsText.setString(std::to_string(p.likes) + " likes");
                        statsText.setCharacterSize(14);
                        statsText.setFillColor(sf::Color(38, 38, 38));
                        statsText.setPosition(contentX + 15, yOffset + 350);
                        window.draw(statsText);

                        // Draw Buttons
                        sf::FloatRect lBnd(contentX + 15, yOffset + 370, 60, 25);
                        sf::RectangleShape lBtn(sf::Vector2f(60, 25));
                        lBtn.setPosition(contentX + 15, yOffset + 370);
                        lBtn.setFillColor(isHover(lBnd, mousePos) ? sf::Color(220, 220, 220) : sf::Color(240, 240, 240));
                        lBtn.setOutlineThickness(1); lBtn.setOutlineColor(sf::Color(219, 219, 219));
                        window.draw(lBtn);

                        sf::Text lTxt;
                        lTxt.setFont(font); lTxt.setString("Like"); lTxt.setCharacterSize(14); lTxt.setFillColor(sf::Color::Black);
                        lTxt.setPosition(contentX + 30, yOffset + 373);
                        window.draw(lTxt);

                        sf::FloatRect cBnd(contentX + 85, yOffset + 370, 80, 25);
                        sf::RectangleShape cBtn(sf::Vector2f(80, 25));
                        cBtn.setPosition(contentX + 85, yOffset + 370);
                        cBtn.setFillColor(isHover(cBnd, mousePos) ? sf::Color(220, 220, 220) : sf::Color(240, 240, 240));
                        cBtn.setOutlineThickness(1); cBtn.setOutlineColor(sf::Color(219, 219, 219));
                        window.draw(cBtn);

                        sf::Text cTxt;
                        cTxt.setFont(font); cTxt.setString("Comment"); cTxt.setCharacterSize(14); cTxt.setFillColor(sf::Color::Black);
                        cTxt.setPosition(contentX + 93, yOffset + 373);
                        window.draw(cTxt);
                    }

                    yOffset += 430;
                }
            } 
            else if (currentView == VIEW_PROFILE) {
                int targetSlot = sn.getUserSlot(viewUserID);
                if (targetSlot == -1 && hasFont) {
                    sf::Text nfTxt;
                    nfTxt.setFont(font);
                    nfTxt.setString("Profile View: User Not Found. (ID: " + std::to_string(viewUserID) + ")");
                    nfTxt.setCharacterSize(24);
                    nfTxt.setFillColor(sf::Color(150, 150, 150));
                    nfTxt.setPosition(contentX, 100);
                    window.draw(nfTxt);
                } else if (targetSlot != -1 && hasFont) {
                    const User& u = sn.getUser(targetSlot);
                    
                    sf::CircleShape pfp(50);
                    pfp.setPosition(contentX, 80 + scrollY);
                    pfp.setFillColor(sf::Color(200, 200, 200));
                    window.draw(pfp);
                    
                    sf::Text unameTxt;
                    unameTxt.setFont(font);
                    unameTxt.setString(u.name);
                    unameTxt.setCharacterSize(30);
                    unameTxt.setFillColor(sf::Color(38, 38, 38));
                    unameTxt.setPosition(contentX + 130, 90 + scrollY);
                    window.draw(unameTxt);
                    
                    sf::Text infoTxt;
                    infoTxt.setFont(font);
                    std::string status = u.isOnline ? "Online" : "Offline";
                    infoTxt.setString("ID: " + std::to_string(u.userID) + " | Age: " + std::to_string(u.age) + " | Score: " + std::to_string(u.activityScore) + " | Status: " + status);
                    infoTxt.setCharacterSize(18);
                    infoTxt.setFillColor(sf::Color(100, 100, 100));
                    infoTxt.setPosition(contentX + 130, 130 + scrollY);
                    window.draw(infoTxt);

                    sf::RectangleShape div(sf::Vector2f(800, 1));
                    div.setFillColor(sf::Color(230, 230, 230));
                    div.setPosition(contentX, 220 + scrollY);
                    window.draw(div);

                    sf::Text recTitle;
                    recTitle.setFont(font);
                    recTitle.setString("Recommended Users (Based on Interests):");
                    recTitle.setCharacterSize(20);
                    recTitle.setFillColor(sf::Color(38, 38, 38));
                    recTitle.setPosition(contentX, 240 + scrollY);
                    window.draw(recTitle);

                    float rY = 280 + scrollY;
                    for (int i = 0; i < sn.getUserCount(); i++) {
                        const User& otherU = sn.getUser(i);
                        if (otherU.userID != u.userID) {
                            int common = u.commonInterests(otherU);
                            if (common > 0) {
                                sf::Text rt;
                                rt.setFont(font);
                                rt.setString(otherU.name + " (" + std::to_string(common) + " shared interests)");
                                rt.setCharacterSize(16);
                                rt.setFillColor(sf::Color(100, 100, 100));
                                rt.setPosition(contentX + 20, rY);
                                window.draw(rt);
                                rY += 30;
                            }
                        }
                    }
                }
            }
            else if (currentView == VIEW_MESSAGES) {
                int targetSlot = sn.getUserSlot(viewUserID);
                if (targetSlot == -1 && hasFont) {
                    sf::Text nfTxt;
                    nfTxt.setFont(font);
                    nfTxt.setString("Messages View: User Not Found. (ID: " + std::to_string(viewUserID) + ")");
                    nfTxt.setCharacterSize(24);
                    nfTxt.setFillColor(sf::Color(150, 150, 150));
                    nfTxt.setPosition(contentX, 100);
                    window.draw(nfTxt);
                } else if (hasFont) {
                    sf::Text headTxt;
                    headTxt.setFont(font);
                    headTxt.setString("Inbox for " + sn.getUser(targetSlot).name);
                    headTxt.setCharacterSize(24);
                    headTxt.setFillColor(sf::Color(38, 38, 38));
                    headTxt.setPosition(contentX, 80 + scrollY);
                    window.draw(headTxt);

                    const LinkedList<Message>& messages = sn.getInbox(viewUserID);
                    float mY = 150 + scrollY;
                    
                    if (messages.size_ == 0) {
                        sf::Text mt;
                        mt.setFont(font);
                        mt.setString("No messages.");
                        mt.setCharacterSize(16);
                        mt.setFillColor(sf::Color(150, 150, 150));
                        mt.setPosition(contentX, mY);
                        window.draw(mt);
                    } else {
                        auto* curr = messages.head;
                        while (curr != nullptr) {
                            sf::Text mt;
                            mt.setFont(font);
                            int sSlot = sn.getUserSlot(curr->data.senderID);
                            std::string sName = sSlot != -1 ? sn.getUser(sSlot).name : "Unknown";
                            mt.setString("From " + sName + ": " + curr->data.content);
                            mt.setCharacterSize(16);
                            mt.setFillColor(sf::Color(38, 38, 38));
                            mt.setPosition(contentX, mY);
                            window.draw(mt);
                            mY += 30;
                            curr = curr->next;
                        }
                    }
                }
            }
            else if (currentView == VIEW_GRAPH) {
                if (hasFont) {
                    sf::Text hd;
                    hd.setFont(font);
                    hd.setString("Network Graph (Visualizing Interconnections)");
                    hd.setCharacterSize(24);
                    hd.setFillColor(sf::Color(38, 38, 38));
                    hd.setPosition(contentX, 80 + scrollY);
                    window.draw(hd);

                    float gY = 130 + scrollY;
                    for (int i = 0; i < sn.getUserCount(); i++) {
                        const User& u = sn.getUser(i);
                        sf::CircleShape node(20);
                        node.setPosition(contentX + (i % 5)*120, gY + (i / 5)*120);
                        node.setFillColor(sf::Color(66, 103, 178));
                        window.draw(node);
                        
                        sf::Text lbl;
                        lbl.setFont(font);
                        lbl.setString(u.name);
                        lbl.setCharacterSize(14);
                        lbl.setFillColor(sf::Color::Black);
                        lbl.setPosition(contentX + (i % 5)*120, gY + (i / 5)*120 + 45);
                        window.draw(lbl);
                    }
                }
            }
            
            // Draw Right Sidebar (Suggestions / Active Users)
            float rightX = contentX + 520;
            if (currentView == VIEW_HOME && hasFont) {
                sf::Text sidebarTitle;
                sidebarTitle.setFont(font);
                sidebarTitle.setString("Suggested for you");
                sidebarTitle.setCharacterSize(14);
                sidebarTitle.setStyle(sf::Text::Bold);
                sidebarTitle.setFillColor(sf::Color(142, 142, 142));
                sidebarTitle.setPosition(rightX, 60);
                window.draw(sidebarTitle);

                float sideY = 100;
                for (int i = 0; i < sn.getUserCount(); i++)
                {
                    const User& u = sn.getUser(i);
                    sf::CircleShape rpfp(14);
                    rpfp.setPosition(rightX, sideY);
                    rpfp.setFillColor(sf::Color(200, 200, 200));
                    window.draw(rpfp);
                    
                    sf::Text userText;
                    userText.setFont(font);
                    userText.setString(u.name);
                    userText.setCharacterSize(14);
                    userText.setStyle(sf::Text::Bold);
                    userText.setFillColor(sf::Color(38, 38, 38));
                    userText.setPosition(rightX + 40, sideY + 5);
                    window.draw(userText);
                    sideY += 45;
                }
            }
        }

        // Draw top right toggle button
        if (hasFont) {
            sf::RectangleShape toggleBtn(sf::Vector2f(130, 30));
            toggleBtn.setPosition(1050, 15);
            sf::FloatRect topRtBounds(1050, 15, 130, 30);
            if (isHover(topRtBounds, mousePos)) {
                toggleBtn.setFillColor(sf::Color(220, 220, 220));
            } else {
                toggleBtn.setFillColor(sf::Color(240, 240, 240));
            }
            toggleBtn.setOutlineColor(sf::Color(200, 200, 200));
            toggleBtn.setOutlineThickness(1);
            window.draw(toggleBtn);

            sf::Text tgTxt;
            tgTxt.setFont(font);
            tgTxt.setString("Online / Offline");
            tgTxt.setCharacterSize(14);
            tgTxt.setStyle(sf::Text::Bold);
            tgTxt.setFillColor(sf::Color(38, 38, 38));
            tgTxt.setPosition(1060, 20);
            window.draw(tgTxt);
        }

        window.display();
    }

    return 0;
}

