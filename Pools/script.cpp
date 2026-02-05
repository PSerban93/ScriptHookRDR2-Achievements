/*
    THIS FILE IS GAMERPSYCHO'S SCRIPT FOR ACHIEVEMENTS IN NON-STEAM COPIES OF RDR2
    @GamerPsychoYT

    build created in D:\SteamLibrary\steamapps\common\Red Dead Redemption 2
*/

#include "script.h"
#include "keyboard.h"
#include <string>
#include <vector>
#include <fstream>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <filesystem> // For std::filesystem::path (C++17 or later)
#include <set>
#include <unordered_map>
#include <cstdint>
#include <algorithm>
#include <windows.h>
#include "..\\inc\\types.h"
#include "..\\inc\\nativeCaller.h"
#include "json.hpp"

// Struct to hold achievement data
struct AchievementData {
    int id;
    std::string name;
};

static uint32_t Joaat(const char* key) {
    uint32_t hash = 0;
    while (*key) {
        char c = *key++;
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
        hash += static_cast<uint8_t>(c);
        hash += (hash << 10);
        hash ^= (hash >> 6);
    }
    hash += (hash << 3);
    hash ^= (hash >> 11);
    hash += (hash << 15);
    return hash;
}

static inline BOOL ChalAchievementIsComplete(Hash categoryHash, Hash achievementHash) {
    return invoke<BOOL>(0x77B97A827739D434, categoryHash, achievementHash);
}

static inline void DisplayObjectiveUI(const char* text) {
    invoke<Void>(0xFA233F8FE190514C, text); // _UILOG_SET_CACHED_OBJECTIVE
    invoke<Void>(0xE9990552DEC71600);       // _UILOG_PRINT_CACHED_OBJECTIVE
    invoke<Void>(0xA3108D6981A5CADB);       // _UILOG_CLEAR_HAS_DISPLAYED_CACHED_OBJECTIVE
    invoke<Void>(0xDFF0D417277B41F8);       // _UILOG_CLEAR_CACHED_OBJECTIVE
}

struct AchievementEntry {
    std::string code;
    std::string name;
    uint32_t codeHash;
};

// Achievement mappings
std::unordered_map<std::string, AchievementData> achievementMappings = {    
    {"ACH_CHP1", {1, "Achievement1"}}, // Back in the Mud
    {"ACH_WNT2", {2, "Achievement2"}}, // Just a Scratch - Complete 'Enter, Pursued by a Memory'
    {"ACH_CHP2", {3, "Achievement3"}}, // To Greener Pastures
    {"ACH_CHP3", {4, "Achievement4"}}, // Settling Feuds
    {"ACH_CHP4", {5, "Achievement5"}}, // Washed Ashore
    {"ACH_CHP5", {6, "Achievement6"}}, // No Traitors
    {"ACH_BE22", {7, "Achievement7"}}, // Third Time Lucky - Complete 'Goodbye, Dear Friend'
    {"ACH_FIN1", {8, "Achievement8"}}, // Redemption
    {"ACH_UPGRADE_C", {9, "Achievement9"}}, // Cowboy Builder - Complete 'A New Jerusalem'
    {"ACH_ENDLESS", {10, "Achievement10"}}, // Endless Summer
    {"ACH_LEND_HAND", {11, "Achievement11"}}, // Lending a Hand
    {"ACH_BESTWEST", {12, "Achievement12"}}, // Best in the West
    {"ACH_GOLDRUSH", {13, "Achievement13"}}, // Gold Rush
    {"ACH_FWB", {14, "Achievement14"}}, // Friends With Benefits
    {"ACH_MINIGAMES", {15, "Achievement15"}}, // Hobby Horse
    {"ACH_B_AND_E", {16, "Achievement16"}}, // Breaking and Entering
    {"ACH_RCKPT", {17, "Achievement17"}}, // Artificial Intelligence
    {"ACH_FROM_RICH", {18, "Achievement18"}}, // Take From the Rich
    {"ACH_TO_POOR", {19, "Achievement19"}}, // Give to the Poor
    {"ACH_DST5", {20, "Achievement20"}}, // Pony Up - Spend $5000 across all shops.
    {"ACH_HONOR", {21, "Achievement21"}}, // Extreme Personality
    {"ACH_RC", {22, "Achievement22"}}, // Western Stranger
    {"ACH_BOUNTY", {23, "Achievement23"}}, // Bountiful
    {"ACH_COLLECT", {24, "Achievement24"}}, // Collector's Item
    {"ACH_RESPECT", {25, "Achievement25"}}, // Paying Respects
    {"ACH_COMP_REQS", {26, "Achievement26"}}, // Errand Boy
    {"ACH_ART", {27, "Achievement27"}}, // It's Art
    {"ACH_CRAFT", {28, "Achievement28"}}, // Self Sufficient
    {"ACH_SKIN", {29, "Achievement29"}}, // Skin Deep
    {"ACH_ZOOLOGIST", {30, "Achievement30"}}, // Zoologist
    {"ACH_FISH", {31, "Achievement31"}}, // It was THIS Big!
    {"ACH_UPGR_W", {32, "Achievement32"}}, // Locked and Loaded
    {"ACH_BEAR", {33, "Achievement33"}}, // Grin and Bear it
    {"ACH_MP_BONDING", {34, "Achievement34"}}, // Trusty Steed
    {"ACH_MP_INTRO", {35, "Achievement35"}}, // Breakout
    {"ACH_MP_SERIES", {36, "Achievement36"}}, // Series Major
    {"ACH_MP_GUN4HIRE", {37, "Achievement37"}}, // Gun For Hire
    {"ACH_MP_FREEMODE", {38, "Achievement38"}}, // Eventful
    {"ACH_MP_BUCKLE", {39, "Achievement39"}}, // Buckle Up
    {"ACH_MP_MVP", {40, "Achievement40"}}, // The Real Deal
    {"ACH_MP_HORSES", {41, "Achievement41"}}, // Horses for Courses
    {"ACH_MP_RANK10", {42, "Achievement42"}}, // Getting Started
    {"ACH_MP_RANK50", {43, "Achievement43"}}, // Notorious
    {"ACH_MP_COUNTER", {44, "Achievement44"}}, // All's Fair
    {"ACH_MP_HOME", {45, "Achievement45"}}, // Home Comforts
    {"ACH_MP_CRAFTAMMO", {46, "Achievement46"}}, // Non-Regulation
    {"ACH_MP_PERSISTENT", {47, "Achievement47"}}, // Posse Up
    {"ACH_MP_CRAFT", {48, "Achievement48"}}, // Master Craftsman
    {"ACH_MP_BUTCHER", {49, "Achievement49"}}, // Butchered
    {"ACH_MP_HERBS", {50, "Achievement50"}}, // Picked to Perfection
    {"ACH_MP_POSSE", {51, "Achievement51"}} // Strength in Numbers
};

// Logging function
void LogToFile(const std::string& text) {
    std::ofstream logFile("GameLog.txt", std::ios::app);
    if (logFile) logFile << text << std::endl;
}

bool g_verboseLog = false;

void LogVerbose(const std::string& text) {
    if (!g_verboseLog) return;
    LogToFile(text);
}

// Get the AppData/Roaming path
std::string GetAppDataRoamingPath() {
    LogVerbose("Entered GetAppDataRoamingPath");
#ifdef _WIN32
    char* appDataPath = nullptr;
    size_t len;
    _dupenv_s(&appDataPath, &len, "APPDATA");
    if (appDataPath) {
        std::string path(appDataPath);
        free(appDataPath);
        return path + "\\GSE Saves\\1174180"; // Return the directory path without the filename
    }
#else
    const char* homeDir = getenv("HOME");
    if (homeDir) {
        return std::string(homeDir) + "/.config/GSE Saves/1174180"; // Return the directory path without the filename
    }
#endif
    LogToFile("Error: Failed to retrieve AppData/Roaming path.");
    return ""; // Return empty string if path retrieval fails
}

// File paths
const std::string achievementDir = GetAppDataRoamingPath();
const std::string achievementFileName = achievementDir + "\\achievements.json";

// JSON library alias
using json = nlohmann::json;

// Store unlocked achievements to avoid writing them multiple times
std::set<std::string> unlockedAchievements; // Now stores achievement names
std::vector<AchievementEntry> allAchievements;
std::vector<AchievementEntry> pendingAchievements;
bool g_lastAchievementsFileExists = false;

// Ensure the directory exists
void EnsureDirectoryExists(const std::string& path) {
    LogVerbose("Entered directory check");
    std::filesystem::path dirPath(path);
    if (!std::filesystem::exists(dirPath)) {
        std::filesystem::create_directories(dirPath);
    }
}

// Load achievements from the JSON file
json LoadAchievements() {
    EnsureDirectoryExists(achievementDir); // Ensure directory exists
    std::ifstream inFile(achievementFileName);
    if (!inFile.is_open() || inFile.peek() == std::ifstream::traits_type::eof()) {
        LogVerbose("Failed to open or read achievements file. Returning empty JSON.");
        return json{};
    }
    try {
        json j;
        inFile >> j;
        return j;
    }
    catch (const std::exception& e) {
        LogToFile("Error parsing achievements file: " + std::string(e.what()));
        return json{};
    }
}

// Save achievements to the JSON file
void SaveAchievements(const json& j) {
    EnsureDirectoryExists(achievementDir); // Ensure directory exists
    std::ofstream outFile(achievementFileName);
    if (!outFile) {
        LogToFile("Failed to open achievements file for writing.");
        return;
    }
    try {
        outFile << j.dump(4);
    }
    catch (const std::exception& e) {
        LogToFile("Error writing to achievements file: " + std::string(e.what()));
    }
}

// Check if an achievement is already written
bool IsAchievementWritten(const json& j, const std::string& achievementName) {
    if (unlockedAchievements.find(achievementName) != unlockedAchievements.end()) {
        return true;  // Already unlocked in memory
    }
    return j.contains(achievementName); // JSON key is the achievement name
}

void BuildAchievementCache() {
    allAchievements.clear();
    allAchievements.reserve(achievementMappings.size());
    for (const auto& pair : achievementMappings) {
        AchievementEntry entry;
        entry.code = pair.first;
        entry.name = pair.second.name;
        entry.codeHash = Joaat(pair.first.c_str());
        allAchievements.push_back(std::move(entry));
    }
}

void InitializeAchievementState() {
    json achievements = LoadAchievements();

    unlockedAchievements.clear();
    pendingAchievements.clear();

    if (achievements.is_object()) {
        for (auto it = achievements.begin(); it != achievements.end(); ++it) {
            unlockedAchievements.insert(it.key());
        }
    }

    pendingAchievements.reserve(allAchievements.size());
    for (const auto& entry : allAchievements) {
        if (unlockedAchievements.find(entry.name) == unlockedAchievements.end()) {
            pendingAchievements.push_back(entry);
        }
    }
}

// Write an achievement to the JSON file
void WriteAchievementToFile(const std::string& achievementName) {
    json achievements = LoadAchievements();

    // Check if the achievement is already written
    if (IsAchievementWritten(achievements, achievementName)) {
        LogVerbose("Achievement " + achievementName + " already written.");
        return;
    }

    // Write the achievement to the JSON file
    achievements[achievementName] = {
        {"earned", true},
        {"earned_time", std::time(nullptr)}
    };

    SaveAchievements(achievements);
    unlockedAchievements.insert(achievementName);
    LogToFile("Achievement " + achievementName + " unlocked.");
}

// Monitor achievements
void MonitorAchievements() {
    LogVerbose("Entered MonitorAchievements.");
    int achievementsPassedCounter = 0; // Counter for newly passed achievements

    try {
        if (pendingAchievements.empty()) {
            return;
        }

        uint32_t param1 = Joaat("SP_ACHIEVEMENTS");

        for (size_t i = 0; i < pendingAchievements.size(); ) {
            const AchievementEntry& achievement = pendingAchievements[i];

            if (ChalAchievementIsComplete(param1, achievement.codeHash)) {
                WriteAchievementToFile(achievement.name);
                achievementsPassedCounter++;

                pendingAchievements[i] = pendingAchievements.back();
                pendingAchievements.pop_back();
                continue;
            }
            ++i;
        }
        // Display the total number of achievements passed
        if (achievementsPassedCounter > 0) {
            std::string msg = std::to_string(achievementsPassedCounter) + " Achievements Passed!";
            DisplayObjectiveUI(msg.c_str());
            LogToFile(std::to_string(achievementsPassedCounter) + " achievements passed.");
        }
    }
    catch (const std::exception& e) {
        LogToFile("Error in MonitorAchievements: " + std::string(e.what()));
    }
}

// Main script loop
void ScriptMain() {
    EnsureDirectoryExists(achievementDir); // Ensure the directory exists
    BuildAchievementCache();
    InitializeAchievementState();
    g_lastAchievementsFileExists = std::filesystem::exists(achievementFileName);

    const uint32_t autoCheckIntervalMs = 2000; // Auto-check every 2 seconds
    uint32_t lastAutoCheck = 0;

    while (true) {
        if (IsKeyDown(VK_F5)) {
            LogVerbose("KEYPRESS DETECTED.");
            DisplayObjectiveUI("Checking Achievements...");
            MonitorAchievements();
        }

        uint32_t now = static_cast<uint32_t>(GetTickCount());
        if (now - lastAutoCheck >= autoCheckIntervalMs) {
            bool fileExists = std::filesystem::exists(achievementFileName);
            if (g_lastAchievementsFileExists && !fileExists) {
                LogToFile("Achievements file missing; rebuilding pending list.");
                InitializeAchievementState();
            }
            g_lastAchievementsFileExists = fileExists;

            MonitorAchievements();
            lastAutoCheck = now;
        }
        scriptWait(50); // Reduce wait time for better responsiveness
    }
}
