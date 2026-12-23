#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include <errno.h>
#include <string.h>
#include <time.h>

#include "files.h"
#include "pageBuilder.h"

#define TEMPLATE_NAME "template.html"
#define TEMPLATE_LEN 13

#define TIMESTAMP_NAME "timestamp"
#define TIMESTAMP_LEN 10

char *PATHNAME = "%s%s\0%s%s/";
char PATHPATH_OFFSET = 5;

time_t prev_build_date = 0;

void pathExplore(int depth, char *if_path, char *of_path, FILE *old_template, time_t old_t_mtime){
	//Get the lengths of if_path and of_path
	int if_path_len = strlen(if_path);
	int of_path_len = strlen(of_path);

	//Open the input file paths
	DIR *if_dir = opendir(if_path);
	if(if_dir == NULL){ //Error Handling
		printf("Error opening %s\n", if_dir);
		switch(errno){
			case ENOENT:
				printf("This directory doesn't exist\n");
				break;
			case ENOTDIR:
				printf("This isn't a directory\n");
				break;
			default:
				printf("I have no clue what happened!\n");
				break;
		}
		return;
	}

	//Open the Output file paths
	DIR *of_dir = opendir(of_path);
	if(of_dir == NULL){
		if(errno == ENOENT){
			printf("%s doesn't exist, creating\n");
			int status = mkdir(of_path, 0775);
			if(status){
				printf("Couldn't create! bailing!\n");
				return;
			}
			of_dir = opendir(of_path);
			if(of_dir == NULL){
				printf("Even after creating I couldn't open. Bailing!\n");
				return;
			}
		}else{
			switch(errno){
				case ENOTDIR:
					printf("This isn't a directory\n");
					break;
				default:
					printf("I have no clue what happened!\n");
					break;
			}
			return;
		}
	}

	/*Check if there is a new template to use*/
	char *template_path = (char *)malloc(if_path_len + TEMPLATE_LEN + 1);
	if(template_path == NULL){
		printf("ERROR! OUT OF MEMORY WHEN CHECKING TEMPLATE NAME/n");
		return;
	}
	sprintf(template_path, "%s%s", if_path, TEMPLATE_NAME);

	//Open
	FILE *template = fopen(template_path, "r");
	time_t template_moddate = getMTime(template_path);
	//If not existent use old
	if(template == NULL){
		free(template_path);
		template_path = NULL;
		if(old_template == NULL){
			printf("Template prev doesn't exist \n");
			return;
		}
		template = old_template;
		template_moddate = old_t_mtime;
	}

	//If the template has been modified since last build then rebuild everything
	char force_rebuild = 0;
	if(template_moddate > prev_build_date)
		force_rebuild = 1;

	/*Start looking through the folders*/
	struct dirent *dir_item;
	struct stat file_stat;
	while((dir_item = readdir(if_dir)) != NULL){
		//Ignore the previous or current dir
		if(!strcmp("..", dir_item->d_name) || 
				!strcmp(".", dir_item->d_name) || 
				!strcmp(TEMPLATE_NAME, dir_item->d_name) ||
				!strcmp(TIMESTAMP_NAME, dir_item->d_name)){
				continue;
		}

		/* Handle finding files and folders */
		if(dir_item->d_type == DT_DIR || dir_item->d_type == DT_REG){
			//If DT_REG check if TXT
			char is_txt = 1;
			char update = 1;
			if(dir_item->d_type == DT_REG){
				if(strcmp(getFileExtension(dir_item->d_name), ".txt"))
					is_txt = 0;
			}

			//Create the string pointer for sprintf
			char *print_string = PATHNAME;

			//Calculate the length of the if file/dir
			char new_str_size = strlen(dir_item->d_name); 
			if(dir_item->d_type == DT_DIR){
				new_str_size += 2; //For the / and \0
				print_string += PATHPATH_OFFSET; //Set offset for Sprintf
			}else{
				new_str_size += 1; //For the \0 on file
			}

			//Create the new if string
			char *if_path_n = (char *)malloc(if_path_len + new_str_size);
			if(if_path_n == NULL){
				printf("ERROR! OUT OF MEMORY ON IF_PATH!\n");
				continue;
			}
			sprintf(if_path_n, print_string, if_path, dir_item->d_name);

			//Check if we should update
			
			if(dir_item->d_type == DT_REG){
				if(stat(if_path_n, &file_stat)){
					printf("Error reading timestamp info file!\n");
					printf("Will update anyways\n");
				}else{
					if(prev_build_date > file_stat.st_mtime){
						update = 0;
						printf("File unchanged since last build\n");
					}
				}
			}

			//Create the new of string
			char *d_out_name = dir_item->d_name;
			if(dir_item->d_type == DT_REG &&
				is_txt){ //Change for DT_REG .txts since .html is longer
				new_str_size += 1; //For the \0 on file
				d_out_name = changeFileExtension(dir_item->d_name, "html");
			}

			char *of_path_n = (char *)malloc(of_path_len + new_str_size);
			if(of_path_n == NULL){
				printf("ERROR! OUT OF MEMORY ON OF_PATH!\n");
				free(if_path_n);
				continue;
			}
			sprintf(of_path_n, print_string, of_path, d_out_name);
			//Check if the of file exists. If it doesn't then we need to rebuild
			if(!force_rebuild){
				struct stat of_stat;
				if(stat(of_path_n, &of_stat)){
					if(errno == ENOENT){
						printf("File doesn't exist, creating\n");
						update = 1;
					}else{
						printf("Error! Couldn't read the of_path_n's file stats\n");
						printf("There might be a permissions fault!\n");
					}
				}
			}
			

			if(dir_item->d_type == DT_DIR){ //Recursion, enter a the folder
				printf("Entering %s\n", if_path_n);
				pathExplore(depth+1, if_path_n, of_path_n, template, template_moddate);
				printf("Exiting\n");
			}else if(is_txt && (update || force_rebuild)){ //Build the HTML file
				printf("Opening %s\n", if_path_n);
				pageBuilder(depth, if_path_n, of_path_n, template);
			}else if(update || force_rebuild){           //Copy everything else  
				printf("Copying %s to %s\n", if_path_n, of_path_n);
				FILE *src = fopen(if_path_n, "rb");
				fseek(src, 0, SEEK_END);
				size_t size = ftell(src);
				rewind(src);
				FILE *dst = fopen(of_path_n, "wb");
				char fc;
				for(size_t i = 0; i < size; i++){
					fc = fgetc(src);
					fputc(fc, dst);
				}
				fclose(src);
				fclose(dst);
			}
			//Free memory
			free(if_path_n);
			free(of_path_n);
			if(d_out_name != dir_item->d_name){
				free(d_out_name);
			}

		}
	}

	//Free everything
	closedir(if_dir);
	closedir(of_dir);

	if(template != old_template){
		fclose(template);
		free(template_path);
	}

}



int main(int argc, char *argv[]){
	if(argc <= 2){
		printf("a.out path/to/src path/to/dst\n");
		return 0;
	}
	//Setup path strings and normalize if needed
	char *if_path = argv[1];
	if(if_path[strlen(if_path) - 1] != '/')
		if_path = normalizePath(argv[1]);

	char *of_path = argv[2];
	if(of_path[strlen(of_path) - 1] != '/')
		of_path = normalizePath(argv[2]);


	//Check if a timestamp exists in the if_path
	
	char *timestamp_path = (char *)malloc(strlen(if_path) + TIMESTAMP_LEN + 2);
	if(timestamp_path == NULL){
		printf("Error! I couldn't allocate memory for finding the Timestamp's path!\n");
		return 1;
	}
	sprintf(timestamp_path, "%s%s", if_path, TIMESTAMP_NAME);
	printf("%s\n", timestamp_path);

	FILE *timestamp_file = fopen(timestamp_path, "r");
	if(timestamp_file != NULL){
		fclose(timestamp_file);
		struct stat timestamp_stat;
		if(stat(timestamp_path, &timestamp_stat)){
			printf("Error reading timestamp info file!\n");
			return 1;
		}
		prev_build_date = timestamp_stat.st_mtime;
	}
	struct tm* time_ptr = localtime(&prev_build_date);
	printf("Last build of website: %s\n", asctime(time_ptr));

	FILE *templ = NULL;

	/*Run Program*/
	pathExplore(0, if_path, of_path, NULL, 0);

	//Update the timestamp
	timestamp_file = fopen(timestamp_path, "w");
	prev_build_date = time(NULL);
	time_ptr = localtime(&prev_build_date);
	fputs("Build date:", timestamp_file);
	fputs(asctime(time_ptr), timestamp_file);

	//Free the memory for the path if needed
	if(if_path != argv[1])
		free(if_path);
	if(of_path != argv[2])
		free(of_path);
	
	fclose(timestamp_file);
	free(timestamp_path);	
	return 0;
}

