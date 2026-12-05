#include <cctype>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <print>
#include <string>
#include <vector>
using namespace std;

enum RoomType { ROOM_SEARCH, ROOM_PAINT, ROOM_DRONE, ROOM_GOAL };
enum FightResult { FIGHT_WON, FIGHT_RAN, FIGHT_LOST, FIGHT_QUIT };

const int STARTING_HEALTH = 30;
const int BASE_DAMAGE = 4;
const int RANDOM_DAMAGE_VALUES = 4;
const int MIN_DRONE_DAMAGE = 1;
const int NO_ROOM = -1;

//colours
const string ANSI_NORMAL = "\033[0m";
const string ANSI_RED = "\033[31m";
const string ANSI_GREEN = "\033[32m";
const string ANSI_CYAN = "\033[36m";

struct Enhancement {
    string name;
    int damageBonus;
    int armorBonus;
};

struct Room {
    int row;
    int col;
    string name;
    string description;
    RoomType type;
    Enhancement reward{};
    int droneHealth = 0;
    int droneDamage = 0;
    bool done = false;
};

struct Direction {
    string name;
    int rowChange;
    int colChange;
};

vector<Room> makeRooms() {
    return {
        {.row = 0, .col = 0, .name = "Loading Dock",
         .description = "Someone left a supply crate by the delivery ramp.",
         .type = ROOM_SEARCH, .reward = {"Shock gloves", 2, 0}},
        {.row = 0, .col = 1, .name = "Body Shop",
         .description = "There's fresh camouflage paint on the workbench.",
         .type = ROOM_PAINT, .reward = {"Camouflage coating", 0, 2}},
        {.row = 0, .col = 2, .name = "Transit Gate",
         .description = "The last train is waiting on the other side.",
         .type = ROOM_GOAL},
        {.row = 0, .col = 3, .name = "Checkpoint",
         .description = "A corporate drone hovers over a road barrier.",
         .type = ROOM_DRONE, .reward = {"Charged battery", 3, 0},
         .droneHealth = 22, .droneDamage = 5},
        {.row = 1, .col = 0, .name = "Back Alley",
         .description = "A courier's supply bag is tucked behind a vending machine.",
         .type = ROOM_SEARCH, .reward = {"Reinforced gloves", 3, 0}},
        {.row = 1, .col = 1, .name = "Repair Stall",
         .description = "An open can of matte paint sits on the bench.",
         .type = ROOM_PAINT, .reward = {"Matte coating", 0, 1}},
        {.row = 1, .col = 2, .name = "Parking Garage",
         .description = "A heavy drone sweeps the garage with a spotlight.",
         .type = ROOM_DRONE, .reward = {"Drone armor plate", 0, 2},
         .droneHealth = 32, .droneDamage = 7}
    };
}

//return the letter and quit if you close input
char askMenuChoice(const vector<string> &options) {
    while (true) {
        for (const string &option : options) {
            print("({}){}  ", option.at(0), option.substr(1));
        }
        cout << "\n> ";

        string input;
        if (!getline(cin, input)) {
            return 'q';
        }
        if (input.size()==1) {
            char choice=tolower(static_cast<unsigned char>(input.at(0)));
            for (const string &option : options) {
                if (choice == tolower(option.at(0))) {
                    return choice;
                }
            }
        }
        println("Enter one of the letters shown.");
    }
}

int getDamage(const vector<Enhancement> &enhancements) {
    int damage=BASE_DAMAGE;
    for (const Enhancement &item : enhancements) {
        damage+=item.damageBonus;
    }
    return damage;
}

int getArmor(const vector<Enhancement> &enhancements) {
    int armor = 0;
    for (const Enhancement &item : enhancements) {
        armor += item.armorBonus;
    }
    return armor;
}

void printStatus(int health, const vector<Enhancement> &enhancements) {
    println("Health: {} | Attack: {} | Armor: {}",
            health, getDamage(enhancements), getArmor(enhancements));
    print("Enhancements:");
    if (enhancements.empty()) {
        print(" none");
    }
    for (const Enhancement &item : enhancements) {
        print(" [{}]", item.name);
    }
    println();
}

void giveReward(Room &room, vector<Enhancement> &enhancements) {
    enhancements.push_back(room.reward);
    room.done = true;
    println("{}You earned {}.{}", ANSI_GREEN, room.reward.name, ANSI_NORMAL);
}

//search and paint rooms
bool doSupplyRoom(Room &room, vector<Enhancement> &enhancements, const string &action) {
    char choice = askMenuChoice({action, "Leave", "Quit"});
    if (choice == tolower(action.at(0))) {
        giveReward(room, enhancements);
    }
    return choice != 'q';
}

FightResult doDroneFight(Room &room, vector<Enhancement> &enhancements, int &health) {
    int droneHealth = room.droneHealth;
    int damage = getDamage(enhancements);
    int armor = getArmor(enhancements);

    while (health > 0 && droneHealth > 0) {
        println("Your health: {} | Drone health: {}", health, droneHealth);
        char choice = askMenuChoice({"Attack", "Run", "Quit"});
        if (choice == 'r') {
            return FIGHT_RAN;
        }
        if (choice == 'q') {
            return FIGHT_QUIT;
        }

        int hit = damage + rand() % RANDOM_DAMAGE_VALUES;
        droneHealth -= hit;
        println("You deal {} damage.", hit);
        if (droneHealth > 0) {
            int droneHit = room.droneDamage - armor;
            if (droneHit < MIN_DRONE_DAMAGE) {
                droneHit = MIN_DRONE_DAMAGE;
            }
            health -= droneHit;
            println("The drone deals {} damage.", droneHit);
        }
    }

    if (health <= 0) {
        return FIGHT_LOST;
    }
    println("You defeated the drone.");
    giveReward(room, enhancements);
    return FIGHT_WON;
}

bool hasDefeatedDrone(const vector<Room> &rooms) {
    for (const Room &room : rooms) {
        if (room.type == ROOM_DRONE && room.done) {
            return true;
        }
    }
    return false;
}

//find exits by looking at coordinates in the room vector
int changeToNewRoom(const vector<Room> &rooms, const Room &room) {
    const vector<Direction> directions = {
        {"North", -1, 0}, {"East", 0, 1}, {"South", 1, 0}, {"West", 0, -1}
    };
    vector<string> options;
    vector<int> nextRooms;
    int roomCount = rooms.size();
    for (const Direction &direction : directions) {
        for (int i = 0; i < roomCount; i++) {
            const Room &next = rooms.at(i);
            if (next.row == room.row + direction.rowChange &&
                next.col == room.col + direction.colChange) {
                options.push_back(direction.name + " (" + next.name + ")");
                nextRooms.push_back(i);
                break;
            }
        }
    }
    options.push_back("Quit");
    nextRooms.push_back(NO_ROOM);

    println("Where do you want to go?");
    char choice = askMenuChoice(options);
    int optionIndex = 0;
    while (choice != tolower(options.at(optionIndex).at(0))) {
        optionIndex++;
    }
    return nextRooms.at(optionIndex);
}

int main() {
    srand(time(0));
    vector<Room> rooms = makeRooms();
    vector<Enhancement> enhancements;
    int currentRoomNum = 0;
    int previousRoomNum = 0;
    int health = STARTING_HEALTH;

    println("{}NIGHT SHIFT{}", ANSI_CYAN, ANSI_NORMAL);
    println("Your last delivery is done, but corporate security locked down the block.");
    println("Defeat a drone and get to the transit gate.");
    while (currentRoomNum != NO_ROOM) {
        Room &currentRoom = rooms.at(currentRoomNum);
        println("\n{}{}{}", ANSI_CYAN, currentRoom.name, ANSI_NORMAL);
        println("{}", currentRoom.description);
        printStatus(health, enhancements);

        if (currentRoom.done) {
            println("You've already completed this room.");
        } else if (currentRoom.type == ROOM_SEARCH){
            if (!doSupplyRoom(currentRoom, enhancements, "Search")) {
                break;
            }
        } else if (currentRoom.type == ROOM_PAINT) {
            if (!doSupplyRoom(currentRoom, enhancements, "Paint armor")) {
                break;
            }
        } else if (currentRoom.type == ROOM_DRONE) {
            FightResult result = doDroneFight(currentRoom, enhancements, health);
            if (result == FIGHT_QUIT) {
                break;
            }
            if (result == FIGHT_LOST) {
                println("{}The drone stops you. Game over.{}", ANSI_RED, ANSI_NORMAL);
                return 0;
            }
            if (result == FIGHT_RAN) {
                currentRoomNum = previousRoomNum;
                println("You retreat to {}.", rooms.at(currentRoomNum).name);
                continue;
            }
        } else if (currentRoom.type == ROOM_GOAL) {
            if (hasDefeatedDrone(rooms)) {
                println("{}The gate slides open. You catch the last train home.{}",
                        ANSI_GREEN, ANSI_NORMAL);
                return 0;
            }
            println("The gate stays locked until you defeat a drone.");
        }

        previousRoomNum = currentRoomNum;
        currentRoomNum = changeToNewRoom(rooms, currentRoom);
    }

    println("You ended the adventure.");
    return 0;
}
