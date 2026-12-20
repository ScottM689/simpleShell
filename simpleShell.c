	//---------------------------------------------

	#include <stdio.h>
	#include <stdlib.h>
	#include <string.h>
	#include <unistd.h>
	#include <dirent.h>
	#include <sys/types.h>
	#include <sys/wait.h>
	#include <sys/stat.h>
	#include <errno.h>

	#define SOI 512
	#define NUMT 50
	#define HIS_SIZE 20

	//Methods Signatures------------------------------------------------------------------------------------------------


	void tokenise(char* token, char** cmds);

	void externalCommand(char** cmds);

	void getpath();

	void setpath(char** cmds);

	void changeDirectory(char** cmds);

	void addHistory(char* input);

	void printHistory();

	char** executeHistory(char** cmds, char* token, char* buffer);

	void saveHistory();

	int loadHistory(char* fileName);

	void setAlias(char** cmds, char** aliases, char** aliasesRef);

	void unAlias(char** cmds, char** aliases, char** aliasesRef);

	void printAlias(char** aliases, char** aliasesRef);

	void saveAliases();

	int loadAliases(char* fileName);

	void clearAliases(char** aliases, char** aliasesRef);

	int arrSize(char** array);

	char* findAlias(char* alias, char** aliases, char** aliasesRef, int count_limit);

	char** findAliases(char** cmds, char** aliases, char** aliasesRef);


	//Global Variables--------------------------------------------------------------------------------------------------

	char history[HIS_SIZE][SOI]; 
	int history_count = 0; 
	int aliasLength = 0;
	int count_limit = 11;
	char** aliases;
	char** aliasesRef;

	//Main--------------------------------------------------------------------------------------------------------------

	int main(void){
	//initialisation
	char** cmds = malloc(sizeof(char*) * NUMT);
	char* input = malloc(sizeof(char) * SOI);
	char* defPath;
	aliases = malloc(sizeof(sizeof(char) * SOI) * NUMT);
	aliasesRef = malloc(sizeof(sizeof(char) * SOI) * NUMT);

	defPath = getenv("PATH");
	chdir("HOME");

	system("clear"); 


	if(!loadHistory(".hist_list")){
	if(!history_count) printf("history file empty!\n");
	/*else {                    //testing history file
		printf("history:\n");
		for (int i = 0; i < history_count; ++i) printf("%d %s\n", i + 1, history[i]);
		}*/          
	}

	loadAliases(".aliases");


	//simulation begins
	while(1) {
	saveHistory();
	saveAliases();

	printf(":) ");

	char* check = fgets(input, SOI, stdin);         //initialise input
	if(!strcmp(input,"\n")) {               //validation for \n input
		continue;
	}

	input[strcspn(input, "\n")] = 0;   
	if(!check || !strcmp(input, "exit")) break;     

	tokenise(input, cmds);
	   

	if(cmds[0]) {
		char** tempCmds;			//use pointer so cmds doesnt heap corrupt causing seg fault

		if(**cmds != '\0' && **cmds != '!') {       //add history from cmds array
			char tempStr[SOI];
			strcpy(tempStr, cmds[0]);
			for (int i = 1; i < arrSize(cmds); i++) {
				strcat(tempStr, " ");
				strcat(tempStr, cmds[i]);
			}
			addHistory(tempStr);
		} 

		
		if(strcmp("alias", cmds[0]) != 0 && strcmp("unalias", cmds[0]) != 0) {
			tempCmds = findAliases(cmds, aliases, aliasesRef);
			if(!tempCmds) continue;
			cmds = tempCmds;
		}

		

		if(**cmds == '!') {
			int i = 0;
			char tempStr[SOI];

			tempCmds = executeHistory(cmds, *cmds, tempStr);
			if(!tempCmds) continue;
			cmds = tempCmds;

			while(strcmp(*cmds, findAlias(*cmds, aliases, aliasesRef, count_limit)) != 0 && i < count_limit) {       //check if alias returns another history invoke which might cause an infinite loop
				tempCmds = findAliases(cmds, aliases, aliasesRef);
				if(!tempCmds) break;
				cmds = tempCmds;
				
				if(!findAlias(*cmds, aliases, aliasesRef, count_limit)) break;		

				//if alias refers to a invoke command
				if(**cmds == '!') {
					tempCmds = executeHistory(cmds, *cmds, tempStr);
					if(!tempCmds) break;
					cmds = tempCmds;
				}
				/*printf("%s\n", findAlias(*cmds, aliases, aliasesRef, count_limit));
				printf("%s\n", *cmds);
				printf("%d\n", i);*/
				i++;
			}

			if(i == count_limit && tempCmds) {		//handle error cases with print statements
				printf("exceeded possible amount of alias expansion!\n"); 
				continue;
			} else if(!tempCmds) continue;
		}


		

		if(!strcmp(cmds[0], "history") && !cmds[1]) {
			printHistory();
		}
		else if(!strcmp(cmds[0], "history") && cmds[1]) {
			printf("'history' can't accept any parameters!\n");
		}
		else if(!strcmp(cmds[0], "getpath") && !cmds[1]) {
			getpath();
		} 
		else if(!strcmp(cmds[0], "getpath") && cmds[1]) {
			printf("\'getpath\' does not take parameters.\n");
		}
		else if(!strcmp(cmds[0], "setpath") && cmds[1] && !cmds[2]) {
			setpath(cmds);
		}
		else if(!strcmp(cmds[0], "setpath") && cmds[1] && cmds[2]) {
			printf("\'setpath\' can only take one parameter.\n");
		}
		else if(!strcmp(cmds[0], "alias") && arrSize(cmds) > 2){
			setAlias(cmds, aliases, aliasesRef);
		} 
		else if(!strcmp(cmds[0], "alias") && cmds[1] && !cmds[2]){
			printf("Incorrect alias syntax!\n");
		}
		else if(!strcmp(cmds[0], "alias") && !cmds[1]) {
			printAlias(aliases, aliasesRef);
		}
		else if(!strcmp(cmds[0], "unalias") && cmds[1] && !cmds[2]) {
			unAlias(cmds, aliases, aliasesRef);
		} 
		else if(!strcmp(cmds[0], "unalias") && cmds[1] && cmds[2]) {
			printf("unalias only accept one parameter!\n");
		} 
		else if(!strcmp(cmds[0], "unalias") && !cmds[1]) {
			printf("Incorrect use of 'unalias', an alias is required as a parameter.\n");
		} 
		else if(!strcmp(cmds[0], "clearAlias") && !cmds[1]) {
			clearAliases(aliases, aliasesRef);
		}
		else if(!strcmp(cmds[0], "clearAlias") && cmds[1]) {
			printf("Inccorrect use of 'clearAlias', it should have no parameters.\n");
		}
		else if(!strcmp(cmds[0], "setpath")){
		  printf("\'setpath\' requires a parameter.\n");
		}
		
		else if(!strcmp(*cmds, "cd") && cmds[1] && !cmds[2]){
			changeDirectory(cmds);
		}
		else if(!strcmp(*cmds, "cd") && cmds[1] && cmds[2]){
			printf("cd can only accept a single parameters!\n");
		}
		else if(!strcmp(*cmds, "cd")){
			changeDirectory(cmds);
		}
		else {
			pid_t pid = fork();
			if(pid < 0) perror("Error, the fork has failed.\n");
			else if(pid == 0) externalCommand(cmds);      //child process to pass tokens into exec
			else if(pid > 0)  wait(NULL);                                           //parent waits for the child to execute command
		}
	}
	else printf("cmds array is empty!\n");

	}

	//free all the mallocs
	free(cmds);                                //free cmds
	free(input);
	free(aliases);
	free(aliasesRef);
	//printf("memory freed!\n");

	setenv("PATH", defPath, 1);
	getpath();
	system("pwd");

	return 0;     //return 0 to indicate successful running of main
	}


	//Methods----------------------------------------------------------------------------------------------------------


	void tokenise(char* input, char** cmds) {
		char delimiter[] = " \t\n;&><|";         //example delimiters: _;&<>|\t\r\n\v\f
		int i = 0;

		//clears array
		while(cmds[i]) cmds[i++] = NULL;


		char temp[SOI];
		strcpy(temp, input);
		i = 0;
		while(temp[i] == ' ') i++;
		if(!temp[i]) {
			printf("Input is invalid.\n");
			return;
		}

				
		//fill array with tokens
		i = 0;                 
		cmds[0] = strtok(input, delimiter);                                      //initialising array of strings(char**) at index 0
		while(i < NUMT - 1) cmds[++i] = strtok(NULL, delimiter);    //NULL to move the next string (strtok will make pointers using cmds)

		//validation of overflow
		if(strtok(NULL, delimiter)) {           //if token[NUMT + 1] doesnt return null, then token inputted > 50
		printf("Too many tokens inputted.\n");
		return;
		}

	}

	//---------------------------------------------

	void externalCommand(char** cmds) {
		if (execvp(cmds[0], cmds) == -1) {      //doesn't matter if it is a condition, exec should take over if != -1
			int i = 0;
			printf("'");
			while(cmds[i]) {
				if (!cmds[i + 1]) printf("%s'", cmds[i]);
				else printf("%s ", cmds[i]);
				i++;
			}
			printf(" is not a valid command, please re-enter.\n");
			perror("Error");
			exit(1);        //ends child process
		}
	}

	//---------------------------------------------

	void getpath() {
		if(!getenv("PATH")) {
			int errNum = errno;     //backs up error number
			perror("Path could not be found");
			printf("\nError: %d\n", errNum);
		}
		else {
			printf("Your current system path is: \n%s\n", getenv("PATH"));
		}
	}

	//---------------------------------------------

	void setpath(char** cmds) {
		char* currentPath = getenv("PATH");
		char* newPath = cmds[1];
		char* updatedPath = (char*) malloc(strlen(currentPath) + strlen(newPath) + 2);

		sprintf(updatedPath, "%s:%s", currentPath, newPath);
		if(setenv("PATH", updatedPath, 1) == -1) {      //set third parameter to non zero value for overwrite
			int errNum = errno;     //backs up error number
			perror("Path could not be found");
			printf("\nError: %d\n", errNum);

		} else printf("Path updated successfully!\n");
		free(updatedPath);
	}

	//---------------------------------------------

	void changeDirectory(char** cmds){
		char s[100];


		if(!cmds[1]) {
			chdir(getenv("PWD"));
		}
		else {
			struct stat a = {0};
			if (!stat(*(cmds+1), &a)){
			  if(S_ISDIR(a.st_mode)) chdir(*(cmds+1));          //checks if the struct 'a' is a directory
			  else {
				  printf("\'%s\' is not a directory!\n", cmds[1]); 
				  return;
			  }
			} 
			else { 
				printf("Invalid directory name/file name, please re-enter.\n");
				perror("stat()");
				return; 
			}
		}
		printf("%s\n", getcwd(s, sizeof(s)));
	}

	//---------------------------------------------

	void addHistory(char* input){

		char temp[SOI];
		strcpy(temp, input);
		int j = 0;
		while(temp[j] == ' ') j++;
		if(!temp[j]) {
			return;
		}

		if(history_count < HIS_SIZE) strcpy(history[history_count++], input); 
		else {
			for(int i = 1; i < HIS_SIZE; i++) {
				strcpy(history[i-1], history[i]);
			}

			strcpy(history[HIS_SIZE-1], input); 
		}
	}

	void printHistory(){
		int i = 0;
		while(i < history_count) {
			printf("%d %s\n", i+1, history[i]);
			i++;
		}
	}

	//---------------------------------------------

	char** executeHistory(char** cmds, char* token, char* buffer){

		char** tempCmds = calloc(NUMT, sizeof(char*));      //calloc to make sure there isnt garbage data
		int i = 0;

		if(token[1] == '!' && !token[2] && history_count) i = history_count - 1;    //for !! case seeing if history_count exist
			
		else
		{                                           // case for !<no> or !-<no> 
			char *endptr = NULL;
			if(token && strlen(token) >= 1) i = (int) strtol(token + 1, &endptr, 10);    			//extrapolate the integer from command
			
			

			if(!i || i > history_count || i < -history_count || (*endptr && *endptr != '\n') || !history_count) {         //validation for if i is within range or if its just garbage string
				if(!history_count) printf("Cannot invoke history, history is empty.\n");
				else if(!i || (*endptr && *endptr != '\n')) printf("Invalid input for history invocation!\n");
				else if(i > history_count || i < -history_count) printf("Number exceed historys range!\n");
				*tempCmds = token; 
				return NULL;
			}

			if(i > 0) i--;              //for !<no> case
			else i = history_count + i;  //for !-<no> case      
		}


		strcpy(buffer, history[i]);        // so it doesnt directly modify history array using tokenise
		for(int i = 1; i < arrSize(cmds); i++) {
			strcat(buffer," ");
			strcat(buffer, cmds[i]);
		}

		tokenise(buffer, tempCmds);
		return tempCmds;
	}

	//---------------------------------------------

	void saveHistory(){
		char buf[SOI];
		if(strcmp(getcwd(buf,sizeof(buf)), getenv("PWD")) != 0) {     //always save to user's home if working directory 
			chdir(getenv("PWD"));
			saveHistory();
			chdir(buf);
			return;
		}

		FILE* hist = fopen(".hist_list", "w+");
		for (int i = 0; i < history_count; i++) {
			fprintf(hist, "%s\n", history[i]);
		}

		fclose(hist);
	}

	//---------------------------------------------

	int loadHistory(char* fileName){
		if (!fileName) {
			perror("Failed to load command history");
			return 1;
		}

		FILE* hist = fopen(fileName, "r");
		if (!hist) {                        //if file doesn't exist or fopen failed 
			char* wd = getenv("PWD");

			if(!wd) {                   //if getenv fails
				int errNum = errno;             //backs up error number
				perror(" could not be found");
				printf("\nError: %d\n", errNum);
				return 1;
			}

			char* newWD = malloc(strlen(wd) + 11);
			sprintf(newWD, "%s/.hist_list", wd);
			hist = fopen(newWD, "w");
			printf("new history file has been made!\n");
			free(newWD);
		}

		char buffer[SOI];
		int i = 0;
		while (fgets(buffer, sizeof buffer, hist)) {        //while there is a string to read
			int stringSize = strcspn(buffer, "\n");
			buffer[stringSize] = '\0';      //sets that newline found with stringSize to '\0'
			strcpy(history[i++], buffer);
			history_count++;
		}

		fclose(hist);
		return 0;
	}


	//---------------------------------------------

	void setAlias(char** cmds, char** aliases, char** aliasesRef){
		int overwrite = 0;
		for(int i = 0; i < aliasLength; i++){
			if(!strcmp(cmds[1], *(aliases + i))){
				printf("alias already exists, overriding old alias!\n");
				unAlias(cmds, aliases, aliasesRef);
				overwrite = 1;
			}
		}

		if(aliasLength >= 10 && !overwrite){
			printf("no more aliases can be set!\n");
			return;
		}

		*(aliases+aliasLength) = malloc(sizeof(char) * SOI);
		*(aliasesRef+aliasLength) = malloc(sizeof(char) * SOI);

		strcpy(*(aliases+aliasLength), cmds[1]);

		char tempStr[SOI] = {0};
		for (int i = 2; i < arrSize(cmds); i++) {
			if (i > 2) strcat(tempStr, " "); // Add space between words
			strcat(tempStr, cmds[i]);
		}

		strcpy(*(aliasesRef+aliasLength), tempStr);
		aliasLength++;
	}

	//---------------------------------------------

	void unAlias(char** cmds, char** aliases, char** aliasesRef) {
		for (int i = 0; i < aliasLength; i++) {
		if (aliases[i] != NULL && strcmp(cmds[1], aliases[i]) == 0) {
			
				// free the memory of the alias we are deleting right now
				free(aliases[i]);
				free(aliasesRef[i]);

				// shift the pointers
				for (int j = i; j < aliasLength - 1; j++) {
					aliases[j] = aliases[j + 1];        
					aliasesRef[j] = aliasesRef[j + 1];
				}
				// set the empty slot to NULL
				aliases[aliasLength - 1] = NULL;
				aliasesRef[aliasLength - 1] = NULL;

				aliasLength--;
				return;
			}
		}
		if(aliasLength == 0) printf("there is no aliases!\n");
		else printf("ERROR: alias not found!\n");
	}

	//---------------------------------------------

	void printAlias(char** aliases, char** aliasesRef){
		int i = 0;

		if(!aliasLength){
			printf("There are no aliases\n");
			return;
		}

		while(i < aliasLength){
			printf("%s: '%s'\n", aliases[i], aliasesRef[i]);
			i++;
		}
	}

	//---------------------------------------------

	void saveAliases() {
		char buf[SOI];
		if(strcmp(getcwd(buf,sizeof(buf)), getenv("PWD")) != 0) {     //validation for if CWD is /home or /bin
			chdir(getenv("PWD"));
			saveAliases();
			chdir(buf);
			return;
		}

		FILE* alias_list = fopen(".aliases", "w+");
		for (int i = 0; i < arrSize(aliases); i++) {
			fprintf(alias_list, "%s ", aliases[i]);
			fprintf(alias_list, "%s\n", aliasesRef[i]);
		}

		fclose(alias_list);
	}

	//---------------------------------------------

	int loadAliases(char* fileName){
		if (!fileName) {
			perror("Failed to load alias history");
			return 1;
		}

		FILE* alias_list = fopen(fileName, "r");
		if (!alias_list) {
			char* wd = getenv("PWD");
			if (!wd) {
				perror("PWD not found");
				return 1;
			}	

			char* newWD = malloc(strlen(wd) + 11);
			sprintf(newWD, "%s/.aliases", wd);
			alias_list = fopen(newWD, "w");
			fclose(alias_list);
			alias_list = fopen(newWD, "r");
			printf("new alias file has been made!\n");
			free(newWD);
		}

		char buffer[SOI];
		int i = 0;

		while (fgets(buffer, sizeof buffer, alias_list) && i < NUMT) {

			char *alias = strtok(buffer, " ");
			char *reference = strtok(NULL, "\n");

			if (!alias || !reference) continue;

			aliases[i] = malloc(SOI);
			aliasesRef[i] = malloc(SOI);

			strcpy(aliases[i], alias);
			strcpy(aliasesRef[i], reference);

			i++;
		}

		aliasLength = i;
		fclose(alias_list);
		return 0;
	}

	//---------------------------------------------

	void clearAliases(char** aliases, char** aliasesRef) {
		aliases = NULL;
		aliasesRef = NULL;
		aliasLength = 0;
	}

	//---------------------------------------------

	int arrSize(char** array) {
	int i = 0;
	while(array[i]) i++;
	return i;
	}

	//---------------------------------------------

	char* findAlias(char* alias, char** aliases, char** aliasesRef, int count_limit) {
		for (int i = 0; i < aliasLength; i++)
		{
		if(!strcmp(alias, aliases[i])) {
			count_limit--;
			if(!count_limit) return NULL;

			return findAlias(aliasesRef[i], aliases, aliasesRef, count_limit);
			}
		}
		return alias;
	}

	//---------------------------------------------

	char** findAliases(char** cmds, char** aliases, char** aliasesRef) {
		char tempStr[SOI];
		int count = 0;
		char** tempCmds = calloc(NUMT, sizeof(char*));

		for (int i = 0; i < arrSize(cmds); i++) { 
				tempCmds[i] = strdup(cmds[i]);
		}

		while(count < count_limit) {
			char* aliasResult = findAlias(tempCmds[0], aliases, aliasesRef, count_limit);   //find alias

			if(!aliasResult) {
				printf("exceeded possible amount of alias expansion!\n"); 
				return NULL;
			}

			if(!strcmp(aliasResult, tempCmds[0])) break;     //base case of when no more aliases are identified
			strcpy(tempStr, aliasResult); 

			char* newTokens[NUMT] = {NULL};         
			tokenise(tempStr, newTokens);

			int shiftAmount = arrSize(newTokens) - 1; 

			//shift cmd array to fit in the parameters if there is any
			if (shiftAmount > 0) {
				for (int i = arrSize(tempCmds); i >= 1; i--) {      
					tempCmds[i + shiftAmount] = tempCmds[i];
				}
			}  

			//after shifting, store the new tokens using strdup to permanently store the elements since tempStr pointer disappears
			//for the next iteration.
			for (int i = 0; i < arrSize(newTokens); i++) { 
				tempCmds[i] = strdup(newTokens[i]);
			}
			count++;
		}

		if(count == count_limit) {
			printf("exceeded possible amount of alias expansion!\n"); 
			return NULL;
		}
		return tempCmds;
	}
