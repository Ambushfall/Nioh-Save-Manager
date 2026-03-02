#include "stdafx.h"
#include "io.h"
#include "SaveEditor.h"
#include <string>

bool argument_exists(std::string arg, int argc, char** argv, int& idx) {
	for (int i = 1; i < argc; i++) {
		if (std::string(argv[i]) == arg) {
			idx = i;
			return true;
		}
	}
	return false;
}

int main(int argc, char* argv[]){
	// TODO:: Set up basic Args prompt
	// Epic => Steam
	// Steam => Epic
	// %USERPROFILE%\Documents\KoeiTecmo\NIOH\SaveData ? => long(epic) || short(steam) => N*Folders
	// EachFolder => Assign ID and Scan for prompt
	// OnEnd => Create folder in outputDir named SAVEDATA[LargestAvailableFolderID + 1]
	// TODO: Reduce scanlines for waiting on Enter, no need for it, we are handling everything internally now.
	printf_s("Save Migration Tool (Epic/Steam)\n");
	printf("Developed for Nioh 1\n");
	printf("\n");
	printf("----------------------------------------------\n\n");

	SaveEditor* se;
	std::string file_prefix = "decr_";

	if(argc==2){
		se = new SaveEditor(std::string(argv[1]));
		se->store_save_file(std::string(argv[1]), file_prefix);
		printf("Success!\n\nPress Enter To Exit...\n");
		std::cin.ignore();
		return 0;
	}

	int idx = 0;

	if (argument_exists("-i", argc, argv, idx)) {
		se = new SaveEditor(std::string(argv[idx+1]));
	}
	else {
		printf("No input file given. Use \"-h\" for help. \n\nPress Enter To Exit...\n");
		std::cin.ignore();
		return 0;
	}

	std::string out_path = argv[idx + 1];
	if (argument_exists("-o", argc, argv, idx)) {
		out_path = std::string(argv[idx + 1]);
		file_prefix = "";
	}

	if (argument_exists("-cs", argc, argv, idx)) {
		//This test looks a bit odd because the file get's automatically decrypted in the SaveEditor constructor
		if (se->is_encrypted()) {
			printf("-cs can only be used on encrypted save files \n\nPress Enter To Exit...\n");
			std::cin.ignore();
			return 1;
		}
		se->set_disable_integrity_check_flags();
		printf("Disabled integrity checks.\n");
	}
	if (argument_exists("-sid", argc, argv, idx)) {
		//This test looks a bit odd because the file get's automatically decrypted in the SaveEditor constructor
		if (se->is_encrypted()) {
			printf("-sid can only be used on encrypted save files \n\nPress Enter To Exit...\n");
			std::cin.ignore();
			return 1;
		}
		int sid = std::stoi(std::string(argv[idx + 1]));
		se->transfer_to_steam_account(sid);
		se->encrypt();
		se->store_save_file(out_path, file_prefix);
		printf("Transfered save file to SteamID %d.\n",sid);
	}

	se->store_save_file(out_path, file_prefix);
	printf("Success! \n\nPress Enter To Exit...\n");
	
	std::cin.ignore();
	return 0;
}

