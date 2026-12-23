#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_COMMAND_LENGTH 50

extern time_t prev_build_date;

void interpretCommand(char *cmd, int depth, FILE *if_file, FILE *of_file, FILE *template);

void root(int depth, FILE *if_file, FILE *of_file, FILE *template){
	while(depth-- != 0)
		fputs("../", of_file);
	return;
}

void prev(int depth, FILE *if_file, FILE *of_file, FILE *template){
	fputs("../", of_file);
	return;
}

void text(int depth, FILE *if_file, FILE *of_file, FILE *template){
	printf("Adding the inner text");
	char c;
	char *command_buffer = (char *)malloc(MAX_COMMAND_LENGTH);
	if(command_buffer == NULL){
		printf("Error out of ram for command buffer!/n");
		return;
	}

	while((c = fgetc(if_file)) != EOF){
		if(c == '{'){
			printf("Found a command character\n");
			char *command_len_pointer = command_buffer;
			while((c = fgetc(if_file)) != EOF && c != '}'){
				if((command_len_pointer - command_buffer) >= 50){
					printf("Error! Command too big or unterminated!\n");
					return;
				}
				*command_len_pointer = c;
				command_len_pointer++;
			}
			*command_len_pointer = '\0';
			interpretCommand(command_buffer, depth, if_file, of_file, template);
		}else{
			fputc(c, of_file);
		}
	}
	free(command_buffer);
	return;
}

void btime(int depth, FILE *if_file, FILE *of_file, FILE *template){
	//Print the time the page was built
	time_t cur_time = time(NULL);
	struct tm* timestr = localtime(&cur_time);
	fputs(asctime(timestr), of_file);
	return;
}

#define NUMBER_OF_COMMANDS 4

char *command_strings = "text\0root\0prev\0btime\0mtime\0{\0}\0";
void (*commands[NUMBER_OF_COMMANDS])(int, FILE *, FILE *, FILE *) = {&text, &root, &prev, &btime};

void interpretCommand(char *cmd, int depth, FILE *if_file, FILE *of_file, FILE *template){
	char *cmd_offset = command_strings;
	for(int i = 0; i < NUMBER_OF_COMMANDS; i++){
		if(!strcmp(cmd_offset, cmd)){
			printf("Found command %s!\n", cmd_offset);
			commands[i](depth, if_file, of_file, template);
			return;
		}
		while(*cmd_offset != '\0')
			cmd_offset++;
		cmd_offset++;
	}
	printf("%s command doesn't exist!\n", cmd);
	return;
}

void pageBuilder(int depth, char *if_path, char *of_path, FILE *template){
	FILE *input_file = fopen(if_path, "r");
	if(input_file == NULL)
		printf("I couldn't open the input!");
	FILE *output_file = fopen(of_path, "w");

	//Get the command buffer ready
	char *command_buffer = (char *)malloc(MAX_COMMAND_LENGTH);
	if(command_buffer == NULL){
		printf("Error out of ram for command buffer!/n");
		return;
	}

	rewind(template);
	char c;
	while((c = fgetc(template)) != EOF){
		if(c == '{'){
			printf("Found a command character\n");
			char *command_len_pointer = command_buffer;
			while((c = fgetc(template)) != EOF && c != '}'){
				if((command_len_pointer - command_buffer) >= 49){
					printf("Error! Command too big or unterminated!\n");
					return;
				}
				*command_len_pointer = c;
				command_len_pointer++;
			}
			*command_len_pointer = '\0';
			interpretCommand(command_buffer, depth, input_file, output_file, template);
		}else{
			fputc(c, output_file);
		}
	}
	fclose(input_file);
	fclose(output_file);
	free(command_buffer);
	return;
}

