#include  <stdio.h>
#include  <sys/types.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>

#define MAX_INPUT_SIZE 1024
#define MAX_TOKEN_SIZE 64
#define MAX_NUM_TOKENS 64

char *buf;
pid_t z_pid[64];
int back_process = 0;
size_t size = 256;
pid_t cur_for_ch_pid ; 

/* Splits the string by space and returns the array of tokens
*
*/
char **tokenize(char *line)
{
  char **tokens = (char **)malloc(MAX_NUM_TOKENS * sizeof(char *));
  char *token = (char *)malloc(MAX_TOKEN_SIZE * sizeof(char));
  int i, tokenIndex = 0, tokenNo = 0;

  for(i =0; i < strlen(line); i++){

    char readChar = line[i];

    if (readChar == ' ' || readChar == '\n' || readChar == '\t'){
      token[tokenIndex] = '\0';
      if (tokenIndex != 0){
	tokens[tokenNo] = (char*)malloc(MAX_TOKEN_SIZE*sizeof(char));
	strcpy(tokens[tokenNo++], token);
	tokenIndex = 0; 
      }
    } else {
      token[tokenIndex++] = readChar;
    }
  }
 
  free(token);
  tokens[tokenNo] = NULL ;
  return tokens;
}


void remove_index(char **array, int *size, int pos) {
    if (pos < 0 || pos >= *size) return; // Invalid index

    // No free() here — we just shift pointers
    for (int i = pos; i < (*size) - 1; i++) {
        array[i] = array[i + 1]; // Shift left
    }

    array[--(*size)] = NULL; // Null-terminate for execvp
}


void reap_background_processes(pid_t *z_pid, int *back_process) {
	int status;
	pid_t pid;

	// Reap zombie processes
	while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
		for (int i = 0; i < *back_process; i++) {
			if (z_pid[i] == pid) {
				printf("Background process finished\n");
				z_pid[i] = z_pid[--(*back_process)]; // Remove from the list
				break;
			}
		}
	}
}


void kill_zombie_processes(pid_t *z_pid, int *back_process) {
	for (int i = 0; i < *back_process; i++) {
		if (kill(z_pid[i], SIGKILL) == -1) {
			perror("Failed to kill background process");
		} else {
			printf("Killed process with PID: %d\n", z_pid[i]);
		}
	}
	*back_process = 0; // Reset the zombie count
}


void sig_handler(int signum) {
	printf("\nCaught signal %d, exiting shell.\n", signum);
	pid_t gpid ; 

	if(setpgid(cur_for_ch_pid, 0) != -1) {

		gpid = getpgid(cur_for_ch_pid);
		if(kill(-gpid , SIGINT) == -1) {
			perror("Failed to send SIGINT to process");
		} else {
			printf("Sent SIGINT to process with PID: %d\n", gpid);    
			; 
		}
	}
}



int main(int argc, char* argv[]) {
	char  line[MAX_INPUT_SIZE];            
	char  **tokens;             
	char *s_arg[MAX_INPUT_SIZE];
	char *p_arg[MAX_INPUT_SIZE];

	int i ;
	int k ;
	int count ;
	int sp_flag = 0;
	int mode = 0; // Mode to check if we are in a command or not
				

	signal(SIGINT, sig_handler) ;

	buf = (char *)malloc(size * sizeof(char));
	if(buf == NULL) {
		perror("malloc failed");
		exit(EXIT_FAILURE);
	}


	while(1) {			
		reap_background_processes(z_pid, &back_process); // Function to reap zombie processes
		


		
		bzero(line, sizeof(line));//set a block of memory to zero
		count = 0;
		k=0;

		//get the current working directory and print it with a prompt
		
		if(getcwd(buf, size) != NULL){
    	    printf("%s$ ", buf);
    	}else{
    	    perror("getcwd() error");
    	    return 1;
    	}

		

		scanf("%[^\n]", line);
		getchar();

		//printf("Command entered: %s (remove this debug output later)\n", line);
		/* END: TAKING INPUT */

		line[strlen(line)] = '\n'; //terminate with new line
		tokens = tokenize(line);	


	   //An empty Command 
	    while(tokens[0] == " "){
		    printf("$ ");
	    }
		//finding the number of tokens
	   
		while (tokens[count] != NULL) {
			count++;
		}


		// If the command is "exit", terminate the shell
		if(strcmp(tokens[0],"exit") == 0){
			if(back_process > 0) {
				kill_zombie_processes(z_pid, &back_process); // Kill any remaining zombie processes
			}
			break; //exit the shell
		}
		

// part E : Serial Execution of commands separated by "&&"

		for(int i=0; i<count; i++){
			if(strcmp(tokens[i],"&&") != 0){
				s_arg[k] = tokens[i]; 
				k++;
			}else{
				s_arg[k] = (char *)NULL;
				k=0;
				mode = 1; 
				
				if(strcmp(s_arg[0], "cd") == 0) {
					if(chdir(s_arg[1]) != 0) {
						printf("cd: %s: No such file or directory\n",s_arg[1]);
						continue;
					} else {
						if(getcwd(buf, size) == NULL){ //Buffer size is small to hold the current directory
							perror("getcwd() error after cd");
							continue;
						}
					}
					continue; 
				}

				pid_t pid = fork();

				if (pid == 0) {
   					if(execvp(s_arg[0], s_arg) == -1) {
						perror("exec failed");
						continue; 
					}
   					
				}else if(pid > 0){
					waitpid(pid,NULL,0);
				}
				
			}
		}


		if(mode == 1) {
			sp_flag = 1;
			s_arg[k] = (char *)NULL;
			if(strcmp(s_arg[0], "cd") == 0) {
				if(chdir(s_arg[1]) != 0) {
					printf("cd: %s: No such file or directory\n",s_arg[1]);
					continue;
				} else {
					if(getcwd(buf, size) == NULL){ 
						perror("getcwd() error after cd");
						continue;
					}
				}
				continue; 
			}
			pid_t pid = fork();
			if (pid == 0) {
   				if(execvp(s_arg[0], s_arg) == -1) {
					perror("exec failed");
					continue; 
				}
			}else if(pid > 0){
				waitpid(pid,NULL,0);
			}
				
		}


// part E(B) :Parallel execution
		mode = 0; 
		sp_flag = 0;
		k=0;

		for(int i=0; i<count; i++){
			if(strcmp(tokens[i],"&&&") != 0){
				p_arg[k] = tokens[i]; 
				k++;
			}else{
				p_arg[k] = (char *)NULL;
				
				mode = 1; 
				
				if(strcmp(p_arg[0], "cd") == 0) {
					if(chdir(p_arg[1]) != 0) {
						printf("cd: %s: No such file or directory\n",p_arg[1]);
					} else {
						if(getcwd(buf, size) == NULL){ //Buffer size is small to hold the current directory
							perror("getcwd() error after cd");
						}
					}
					continue; 
				}

				pid_t pid = fork();

				if (pid == 0) {
   					if(execvp(p_arg[0], p_arg) == -1) {
						perror("exec failed");
					}
   					
				}else if(pid > 0){
					waitpid(pid,NULL,0);
				}
				for(int j = 0; j < k; j++) {
					p_arg[j] = ""; // Free the memory allocated for the s_argument
				}
				k=0;
				
			}
		}


		if(mode == 1) {
			sp_flag = 1;
			p_arg[k] = (char *)NULL;
			if(strcmp(p_arg[0], "cd") == 0) {
				if(chdir(p_arg[1]) != 0) {
					printf("cd: %s: No such file or directory\n",p_arg[1]);
				} else {
					if(getcwd(buf, size) == NULL){ 
						perror("getcwd() error after cd");
					}
				}
				continue; 
			}
			pid_t pid = fork();
			if (pid == 0) {
   				if(execvp(p_arg[0], p_arg) == -1) {
					perror("exec failed");
				}
			}else if(pid > 0){
				waitpid(pid,NULL,WNOHANG); // Don't wait for the background process
			}
				
		}

		

		

	   //implementation of "cd" command`
		if(strcmp(tokens[0], "cd") == 0) {
			if(chdir(tokens[1]) != 0) {
				printf("cd: %s: No such file or directory\n",tokens[1]);
			} else {
				if(getcwd(buf, size) == NULL){ //Buffer size is small to hold the current directory
					perror("getcwd() error after cd");
				}
			}
			continue; 
		}
	   
	   //Creation of the new process 
		pid_t pid;

		if(strcmp(tokens[count-1], "&") == 0){
			
			
			remove_index(tokens, &count, count-1); // Remove the last token

			pid = fork();
        	if (pid == 0) {
   			
   				execvp(tokens[0], tokens);
   				perror("exec failed");
   				exit(1);
			} 
			else if (pid > 0) {
				z_pid[back_process++] = pid; // Store the PID of the background process
			    waitpid(pid, NULL, WNOHANG); // Don't wait for the background process
			    printf("[%d] %d\n",back_process,pid);
			       
			}
		}
		else{
    	    pid = fork();
    	    if(pid == 0){
					// Store the current process ID
    	            execvp(tokens[0],tokens) ;
					fprintf(stderr,"%s: command not found\n",tokens[0]);   //Invalid Command
    	    }else if(pid < 0 ){
    	            printf("Child is not created! \n");
    	            continue; 
    	    }else{
					
					cur_for_ch_pid = pid;
    	            int status;
    	            waitpid(pid, &status, 0);

					if (WIFEXITED(status)) {
    	                     printf("EXITSTATUS: %d\n", WEXITSTATUS(status));
    	             } else {
    	                     printf("Command terminated abnormally.\n");
    	             }

    	    }
		}


	
	/*
		for(i=0;tokens[i]!=NULL;i++){
			printf("found token %s (remove this debug output later)\n", tokens[i]);
		}*/


		// Freeing the allocated memory	
		for(i=0;tokens[i]!=NULL;i++){
			free(tokens[i]);
		}
		free(tokens);

	


		if(sp_flag == 1) {
			continue;
		}

	}
	return 0;
}
