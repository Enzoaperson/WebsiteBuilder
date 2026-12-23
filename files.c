#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <time.h>

char *getFileName(char *path){
	//Create the variables
	int size = strlen(path);
	char *last_slash = path;

	//While we're walking through the string
	while(*path != '\0'){
		if(*path == '/'){ //If we find a slash
			last_slash = (path+1);
		}
		path++;
	}

	//If this doesn't have a file name
	if(*last_slash == '\0'){
		return NULL;
	}else{
		return last_slash;
	}
}

char *getFileExtension(char *path){
	//Create the variables
	int size = strlen(path);
	char *last_dot = path;

	//While we're walking through the string
	while(*path != '\0'){
		if(*path == '.'){ //If we find a dot
			last_dot = (path);
		}
		path++;
	}

	//If this doesn't have a file name
	if(*last_dot == '\0'){
		return NULL;
	}else{
		return last_dot;
	}
}

char *changeFileExtension(char *path, char *exe){
	char *s = path;
	
	//Look for where the extension starts
	while(*s != '.' && *s != '\0')
		s++;
	//If I couldn't find a . then return NULL
	if(*s == '\0')
		return NULL;
	s++;
	char *new_extension = (char *)malloc((s - path) + strlen(exe) + 1);
	memcpy(new_extension, path, (s-path));
	strcpy(new_extension + (s-path), exe);
	//printf("%s\n", new_extension);
	return new_extension;
}

char *normalizePath(char *path){
	//Paths created need to be freed
	char *path_normalized = (char *)malloc(strlen(path) + 1);
	if(path_normalized == NULL){
		printf("Not enough memory to normalize this path!\n");
		return NULL;
	}
	sprintf(path_normalized, "%s/", path);
	return path_normalized;
}

time_t getMTime(char *path){
	struct stat s;
	if(stat(path, &s)){
		return 0;
	}else{
		return s.st_mtime;
	}
}


#ifdef TEST_FILES
int main(){
	char *test1 = "/home/enzo/test/test.wwwwwwfrkdjfdaf";
	char *test2 = "asdf.txt";
	char *test3 = "/";
	printf("%s\n", getFileName(test1));
	printf("%s\n", getFileName(test2));
	printf("%d\n", getFileName(test3) == NULL);

	char *test4 = changeFileExtension(test1, "html");
	return 0;	
}
#endif
