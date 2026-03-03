#include "stdafx.h"
#include "io.h"
#include "SaveEditor.h"
#include <iostream>
#include <string>
#include <vector>
#include <filesystem>
#include <algorithm>
#include <map>

namespace fs = std::filesystem;

// 1. Define Migration Modes
enum class MigrationMode {
	EPIC_TO_STEAM = 1,
	STEAM_TO_EPIC = 2,
	EXIT = 0,
	INVALID = -1
};

// Create a mapping from Color enum values to corresponding
// strings
std::map<MigrationMode, std::string> ModeToString = { { MigrationMode::EPIC_TO_STEAM, "Epic to Steam" },
									 { MigrationMode::STEAM_TO_EPIC, "Steam to Epic" },
									 { MigrationMode::EXIT, "Exit" } };

// Function to convert a Color enum value to its string
// representation
std::string enumToString(MigrationMode mode)
{
	return ModeToString[mode];
}

const MigrationMode MigrationModeVector[] = { MigrationMode::EXIT, MigrationMode::EPIC_TO_STEAM, MigrationMode::STEAM_TO_EPIC };


struct SaveSlot {
	int index;
	fs::path folder_path;
};
#pragma warning(disable: 4996)
// --- Helper Functions ---
std::string get_base_path() {
	const char* user_profile = std::getenv("USERPROFILE");
	if (!user_profile) return "";
	return (fs::path(user_profile) / "Documents" / "KoeiTecmo" / "NIOH" / "Savedata").string();
}

std::pair<std::string, std::string> find_ids(const std::string& base_path) {
	std::string sid = "", eid = "";
	if (!fs::exists(base_path)) return { sid, eid };
	for (const auto& entry : fs::directory_iterator(base_path)) {
		if (!entry.is_directory()) continue;
		std::string name = entry.path().filename().string();
		if (std::all_of(name.begin(), name.end(), ::isdigit)) sid = name;
		else if (name.length() > 20) eid = name;
	}
	return { sid, eid };
}

std::vector<SaveSlot> scan_slots(fs::path platform_path) {
	std::vector<SaveSlot> slots;
	if (!fs::exists(platform_path)) return slots;
	for (const auto& entry : fs::directory_iterator(platform_path)) {
		std::string name = entry.path().filename().string();
		if (name.find("SAVEDATA") == 0 && name.length() > 8) {
			try {
				int idx = std::stoi(name.substr(8));
				slots.push_back({ idx, entry.path() });
			}
			catch (...) {}
		}
	}
	std::sort(slots.begin(), slots.end(), [](const SaveSlot& a, const SaveSlot& b) { return a.index < b.index; });
	return slots;
}

MigrationMode get_user_choice() {
	std::cout << "Enter a number from the selection: ";
	std::string input;
	std::getline(std::cin, input);
	try {
		int choice = std::stoi(input);
		return static_cast<MigrationMode>(choice);
	}
	catch (...) { return MigrationMode::INVALID; }
}

// --- Main Migration Logic ---

int main() {
	printf("Nioh Save Migration Tool\n========================\n");

	std::string base = get_base_path();
	auto [sid, eid] = find_ids(base);

	printf("Detected SteamID: %s\nDetected EpicID:  %s\n\n", sid.c_str(), eid.c_str());
	
	for (MigrationMode mod : MigrationModeVector) {
		printf("[%d] %s\n", static_cast<int>(mod), enumToString(mod).c_str());
	}
	
	SaveEditor* se;
	
	MigrationMode mode = get_user_choice();
	if (mode == MigrationMode::EXIT) return 0;

	try {
		switch (mode) {
		case MigrationMode::EPIC_TO_STEAM: {
			printf("\n[Mode] Epic -> Steam\n");
			fs::path src_root = fs::path(base) / eid;
			fs::path dst_root = fs::path(base) / sid;

			auto source_slots = scan_slots(src_root);
			if (source_slots.empty()) { printf("No Epic saves found.\n"); break; }

			// 1. User selects Epic Slot
			for (const auto& s : source_slots) printf("[%d] %s\n", s.index, s.folder_path.filename().string().c_str());
			printf("Select Epic slot to migrate: ");
			int idx; std::cin >> idx;

			auto it = std::find_if(source_slots.begin(), source_slots.end(), [idx](const SaveSlot& s) { return s.index == idx; });
			if (it == source_slots.end()) break;

			// 2. Slot Automation: Target next Steam index
			auto target_slots = scan_slots(dst_root);
			int max_idx = -1;
			for (const auto& s : target_slots) if (s.index > max_idx) max_idx = s.index;

			char folder_name[16];
			sprintf_s(folder_name, "SAVEDATA%02d", max_idx + 1);
			fs::path final_path = dst_root / folder_name;
			fs::create_directories(dst_root / folder_name);

			// 3. Process: Decrypt Epic -> Set SteamID -> Save to Steam
			std::string source_file = (it->folder_path / "SAVEDATA.BIN").string();
			se = new SaveEditor(source_file);

			if (se->is_encrypted()) {
				printf("-cs can only be used on encrypted save files \n\nPress Enter To Exit...\n");
				std::cin.ignore();
				return 1;
			}
			printf("Disabled integrity checks.\n");
			se->set_disable_integrity_check_flags();

			int steam_id_int = std::stoi(sid); // Fix for E0461
			se->transfer_to_steam_account(steam_id_int);
			se->encrypt();
			se->store_save_file(std::string("SAVEDATA.BIN"));

			if (fs::exists("SAVEDATA.BIN")) {
                fs::rename("SAVEDATA.BIN", final_path / "SAVEDATA.BIN");
                printf("Success! Migrated to: %s\n", folder_name);
            } else {
                printf("Error: Failed to generate SAVEDATA.BIN locally.\n");
            }
			break;
		}

		case MigrationMode::STEAM_TO_EPIC: {
			printf("\n[Mode] Steam -> Epic\n");
			fs::path src_root = fs::path(base) / sid;
			fs::path dst_root = fs::path(base) / eid;

			auto source_slots = scan_slots(src_root);
			if (source_slots.empty()) { printf("No Steam saves found.\n"); break; }

			// 1. User selects Steam Slot
			for (const auto& s : source_slots) printf("[%d] %s\n", s.index, s.folder_path.filename().string().c_str());
			printf("Select Steam slot to migrate: ");
			int idx; std::cin >> idx;

			auto it = std::find_if(source_slots.begin(), source_slots.end(), [idx](const SaveSlot& s) { return s.index == idx; });
			if (it == source_slots.end()) break;

			// 2. Slot Automation: Target next Epic index
			auto target_slots = scan_slots(dst_root);
			int max_idx = -1;
			for (const auto& s : target_slots) if (s.index > max_idx) max_idx = s.index;

			char folder_name[16];
			sprintf_s(folder_name, "SAVEDATA%02d", max_idx + 1);
			fs::path final_dir = dst_root / folder_name;
			fs::create_directories(final_dir);

			// 1. Decrypt locally
			std::string source_file = (it->folder_path / "SAVEDATA.BIN").string();
			se = new SaveEditor(source_file);
			se->set_disable_integrity_check_flags();
			//se->encrypt();
			se->store_save_file(std::string("SAVEDATA.BIN"), "");

			// 2. Patch Epic ID at 0x80 locally
			std::fstream f("SAVEDATA.BIN", std::ios::in | std::ios::out | std::ios::binary);
			if (f.is_open()) {
				f.seekp(0x80);
				char buffer[32] = { 0 };
				memcpy(buffer, eid.c_str(), std::min(eid.length(), (size_t)31));
				f.write(buffer, 32);
				f.close();
			}

			// 3. Re-encrypt locally
			SaveEditor* senc;
			senc = new SaveEditor(std::string("SAVEDATA.BIN"));
			senc->encrypt();
			senc->store_save_file(std::string("SAVEDATA.BIN"), "");

			// 4. Patch Header at 0x10 locally
			f.open("SAVEDATA.BIN", std::ios::in | std::ios::out | std::ios::binary);
			if (f.is_open()) {
				f.seekp(0x10);
				unsigned char header_fix[] = { 0x0B, 0x3B, 0xCD, 0x78 };
				f.write(reinterpret_cast<char*>(header_fix), 4);
				f.close();
			}

			// 5. Move to final destination
			if (fs::exists("SAVEDATA.BIN")) {
				fs::rename("SAVEDATA.BIN", final_dir / "SAVEDATA.BIN");
				printf("Success! Migrated to: %s\n", folder_name);
			}
			break;
		}
		}
	}
	catch (const std::exception& e) { printf("\nError: %s\n", e.what()); }

	printf("\nPress Enter to exit...");
	std::cin.ignore(); std::cin.get();
	return 0;
}
