// The MIT License (MIT)
// 
// Copyright (c) 2023 Trevor Bakker 
// 
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
// 
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
// 
// 
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
// THE SOFTWARE.

#define _GNU_SOURCE

#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <signal.h>
#include <fcntl.h>

#define WHITESPACE " \t\n"      // We want to split our command line up into tokens
                                // so we need to define what delimits our tokens.
                                // In this case  white space
                                // will separate the tokens on our command line

#define MAX_COMMAND_SIZE 128    // The maximum command-line size

#define MAX_NUM_ARGUMENTS 11     // Mav shell currently only supports one argument
#define MAX_HISTORY 50 //maximum amount of history logs we will save


static void handle_signal (int sig )
{
  printf ("Caught signal %d\n", sig );
}

int main()
{
  int counter = 0; //for history array
  char* history[MAX_HISTORY]; //history array

  struct sigaction act;
 
  /*
    Zero out the sigaction struct
  */ 
  memset (&act, '\0', sizeof(act));
 
  /*
    Set the handler to use the function handle_signal()
  */ 
  act.sa_handler = &handle_signal;

  if (sigaction(SIGINT , &act, NULL) < 0) 
  {
    perror ("sigaction: ");
    return 1;
  } //honestly this was very much from the sigint.c example

  if (sigaction(SIGTSTP , &act, NULL) < 0) 
  {
    perror ("sigaction: ");
    return 1;
  } //same as ctrl^c, sigint, but with keyword sigtstp

  char * command_string = (char*) malloc( MAX_COMMAND_SIZE );

  for(int i = 0; i < MAX_HISTORY; i++)
  {
    history[i] = malloc(sizeof(char)*MAX_COMMAND_SIZE); //allocate memory for the histroy array
  }

  while( 1 )
  {
    // Print out the msh prompt
    printf ("msh> ");
    
    // Read the command from the commandline.  The
    // maximum command that will be read is MAX_COMMAND_SIZE
    // This while command will wait here until the user
    // inputs something since fgets returns NULL when there
    // is no input
    while( !fgets (command_string, MAX_COMMAND_SIZE, stdin) );

    
    /* Parse input */
    char *token[MAX_NUM_ARGUMENTS];

    for( int i = 0; i < MAX_NUM_ARGUMENTS; i++ )
    {
      token[i] = NULL;
    }

    int   token_count = 0;                                 
                                                           
    // Pointer to point to the token
    // parsed by strsep
    char *argument_ptr = NULL;                                         
                                                           
    char *working_string  = strdup( command_string );                

    // we are going to move the working_string pointer so
    // keep track of its original value so we can deallocate
    // the correct amount at the end
    char *head_ptr = working_string;

    // Tokenize the input strings with whitespace used as the delimiter
    while ( ( (argument_ptr = strsep(&working_string, WHITESPACE ) ) != NULL) && 
              (token_count<MAX_NUM_ARGUMENTS))
    {
      token[token_count] = strndup( argument_ptr, MAX_COMMAND_SIZE );
      if( strlen( token[token_count] ) == 0 )
      {
        token[token_count] = NULL;
      }
        token_count++;
    }

    // Now print the tokenized input as a debug check
    // \TODO Remove this for loop and replace with your shell functionality

    //check for pipes



    //int token_index  = 0;
    //logic: if elses for all the built ins
    //more explanation: basically, the built ins have very
    //straightforward logic. the shell is just checking if a specific one is called, 
    //at any given time. strcmp is used to determine which command was entered


    strcpy(history[counter], command_string); //save commands into array
    counter++; //update history count

    if(counter == MAX_HISTORY)
    {
      for(int i = 0; i < MAX_HISTORY; i++)
      {
        strcpy(history[i], history[i+1]); //when the history array is full, start shifting everything back by one
      }
    }



    //if nothing is entered (null), continue normally
    if(token[0] == NULL)
    {
      continue;
    }

    //exit
    else if(strcmp(token[0], "exit") == 0)
    {
      exit(0);
    }

    //quit
    else if(strcmp(token[0], "quit") == 0)
    {
      exit(0);
    }

    //cd logic: 
    else if(strcmp(token[0], "cd") == 0)
    {
      chdir(token[1]); //use chdir with token #1 because token #0 is cd, so need #1
    }

    else if(strcmp(token[0], "history") == 0)
    {
      for(int i = 0; i < counter; i++)
      {
        printf("[%d] %s", i, history[i]);
      }
    }

    // strcpy(history[counter], command_string); //save commands into array
    // counter++; //update history count

    // if(counter == MAX_HISTORY)
    // {
    //   for(int i = 0; i < MAX_HISTORY; i++)
    //   {
    //     strcpy(history[i], history[i+1]); //when the history array is full, start shifting everything back by one
    //   }
    // }

    // if(strcmp(token[0], "history") == 0)
    // {
    //   for(int i = 0; i < counter; i++)
    //   {
    //     printf("[%d] %s", i, history[i]);
    //   }
    // }

    //fork logic: first, call fork()
    //check for the 3 conditions of fork
  
    else
    {
      pid_t pid = fork();

      if( pid == -1 ) // <0 is an error
      {
        printf("%s Command not found. \n", token[0]);
        exit(EXIT_FAILURE);
      }

      else if(pid == 0) //we are in the child process!
      {
        //checking for redirect
        for(int i = 1; i < token_count; i++)
        {
          if(token[i] != NULL && !strcmp(token[i], ">"))
          {
            int fd = open(token[i+1], O_RDWR | O_CREAT, S_IRUSR | S_IWUSR); //when a token is >, take the file after to open
            dup2(fd, 1);
            close(fd);
            token[i] = NULL; //reset 
          }
        }
        int error = execvp(token[0], token);
        if(error == -1)
        {
          printf("%s: Command not found. \n", token[0]);
        }
        exit(0);
      }

      else //we are in the parent process when >0
      {
        int status;
        waitpid(pid, &status, 0 );
      }
    }

    // Cleanup allocated memory
    for( int i = 0; i < MAX_NUM_ARGUMENTS; i++ )
    {
      if( token[i] != NULL )
      {
        free( token[i] );
      }
    }

    free( head_ptr );

  }

  free( command_string );

  return 0;
  // e1234ca2-76f3-90d6-0703ac120004
}