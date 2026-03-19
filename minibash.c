#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>

// required global variables
char *program_name = NULL;
/*
    Rule-3
    argc of any normal command/program must be >= 1 and <= 4
*/
// function prototypes
// reads the command line typed by the user
ssize_t read_command_line(char **cmd_line, size_t *cmd_line_size);

// removes '\n' that getline adds at the end
void remove_trailing_newline(char *cmd_line);

// checks if user entered nothing
int is_empty_command_line(const char *cmd_line);

// handles normal commands
void process_normal_commands(const char *cmd_line);

// checks if argument count is valid according to rule 3
int validate_cmd_arg_count(int cmd_arg_count);

// parses command line into argv style argument array
int parse_cmd_line_into_argv(char *cmd_line_copy, char ***argv, int *cmd_arg_count);

// runs command using fork and exec
void execute_normal_command(char **argv);

// dispatches coresponding command based on cmd_line
void dispatch_command(const char *cmd_line);

// handles killmb command from user input
int handle_killmb_command(const char *cmd_line);

// handle killallmb command from user input
int handle_killallmb_command(const char *cmd_line);

// used to get base name of program (ex: need 'minibash' not './minibash' )
char *get_base_name(char *path);

int main(int argc, char *argv[])
{

    program_name = get_base_name(argv[0]); // store program name

    char *command_line = NULL;    // pointer that will store user input from stdin
    size_t command_line_size = 0; // size used by getline()
    // running infinite loop to keep the shell running
    while (1)
    {
        // read the command line from the user
        ssize_t number_of_characters_read = read_command_line(&command_line, &command_line_size);

        // if getline returns -1, input ended (Ctrl+D)
        if (number_of_characters_read == -1)
        {
            printf("\n");
            break; // exit shell loop
        }

        // remove newline character at the end
        remove_trailing_newline(command_line);

        // if user typed nothing, it just continue
        if (is_empty_command_line(command_line))
        {
            continue;
        }

        // dispatches command
        dispatch_command(command_line);
    }
    // free memory used by getline()
    free(command_line);
    return 0;
}

// dispatches coresponding command based on cmd_line
void dispatch_command(const char *cmd_line)
{
    if (cmd_line == NULL)
    {
        return;
    }
    // handle killmb command here
    if (handle_killmb_command(cmd_line))
    {
        return;
    }
    // handle killallmb command here
    if (handle_killallmb_command(cmd_line))
    {
        return;
    }
    // handle normal command
    process_normal_commands(cmd_line);
}

// reads command line from user dynamically
ssize_t read_command_line(char **cmd_line, size_t *cmd_line_size)
{
    printf("minibash$ "); // print shell prompt
    fflush(stdout);       // force prompt to appear immediately at stdout

    // getline() dynamically reads full line from stdin
    return getline(cmd_line, cmd_line_size, stdin);
}

// removes newline added by getline() at the end
void remove_trailing_newline(char *cmd_line)
{
    // if pointer is NULL just return
    if (cmd_line == NULL)
    {
        return;
    }

    // find length of command line string
    size_t cmd_line_length = strlen(cmd_line);

    // if last character is new-line replace it with '\0'(null char)
    if (cmd_line_length > 0 && cmd_line[cmd_line_length - 1] == '\n')
    {
        cmd_line[cmd_line_length - 1] = '\0';
    }
}

// checks if the command is empty
int is_empty_command_line(const char *cmd_line)
{
    // if pointer is NULL treat as empty
    if (cmd_line == NULL)
    {
        return 1;
    }

    // return true if cmd_line string length is zero
    return strlen(cmd_line) == 0;
}

// handles the execution of normal commands
void process_normal_commands(const char *cmd_line)
{
    // create a copy because strtok modifies the string
    char *cmd_line_copy = strdup(cmd_line);

    // check if memory allocation failed
    if (cmd_line_copy == NULL)
    {
        perror("strdup"); // prints error message
        return;
    }

    char **argv = NULL;    // dynamic array for arguments
    int cmd_arg_count = 0; // counter for number of arguments

    // parse command-line into argv array
    int parse_result = parse_cmd_line_into_argv(cmd_line_copy, &argv, &cmd_arg_count);

    // check if memory allocation failed during parsing
    if (parse_result == -1)
    {
        free(cmd_line_copy); // free used memory
        return;
    }

    // checks if argument count invalid according to rule 3
    if (parse_result == 0 || !validate_cmd_arg_count(cmd_arg_count))
    {
        fprintf(stderr, "Error: argc of command must be >= 1 and <= 4\n");
        // free allocated memory
        free(argv);
        free(cmd_line_copy);
        return;
    }

    // execute the command using fork + exec
    execute_normal_command(argv);
    // free allocated memory
    free(argv);
    free(cmd_line_copy);
}

// checks rule-3 condition
int validate_cmd_arg_count(int cmd_arg_count)
{
    // return true if argc is between 1 and 4
    return (cmd_arg_count >= 1 && cmd_arg_count <= 4);
}

// converts command-line into argv array
int parse_cmd_line_into_argv(char *cmd_line_copy, char ***argv, int *cmd_arg_count)
{
    *argv = NULL;       // initialize argv pointer
    *cmd_arg_count = 0; // initialize argument counter

    // get first token separated by space or tab
    char *current_token = strtok(cmd_line_copy, " \t");

    // loop to get other tokens one by one
    while (current_token != NULL)
    {
        // increase argument count
        (*cmd_arg_count)++;

        // rule-3 check [argc cannot exceed 4]
        if ((*cmd_arg_count) > 4)
        {
            free(*argv); // free allocated memory
            *argv = NULL;
            return 0;
        }

        // resize argv array to store next argument
        char **resized_argv = realloc(*argv, ((*cmd_arg_count) + 1) * sizeof(char *));

        // handle if realloc fails
        if (resized_argv == NULL)
        {
            perror("realloc"); // prints error message
            free(*argv);       // free memory
            *argv = NULL;
            *cmd_arg_count = -1;
            return -1;
        }

        // update argv pointer
        *argv = resized_argv;

        // store token into argv array
        (*argv)[*cmd_arg_count - 1] = current_token;

        // move to next token
        current_token = strtok(NULL, " \t");
    }

    // if no arguments found
    if (*cmd_arg_count == 0)
    {
        free(*argv); // free used memory
        *argv = NULL;
        return 0;
    }

    // last argv element must be NULL for execvp function
    (*argv)[*cmd_arg_count] = NULL;
    return 1;
}

// it executes command using fork and exec
void execute_normal_command(char **argv)
{
    // create child process
    pid_t child_process_id = fork();

    if (child_process_id < 0)
    {
        perror("fork"); // prints error message
        return;
    }

    // child process
    if (child_process_id == 0)
    {
        // replace child process with command
        execvp(argv[0], argv);
        // if exec fails print error
        perror("execvp");
        exit(1);
    }
    // parent waits for child to finish the process
    waitpid(child_process_id, NULL, 0);
}

// function used to handle killmb command
int handle_killmb_command(const char *cmd_line)
{
    // if no command is given, do nothing
    if (cmd_line == NULL)
    {
        return 0;
    }
    // check if the user given input exactly "killmb" cmd
    if (strcmp(cmd_line, "killmb") == 0)
    {
        // print message before killing the minibash
        // printf("Terminating ...\n");
        // kill the current process which means this minibash program itself
        kill(getpid(), SIGKILL);
        // return 1 means command is handled
        return 1;
    }
    // if command is not "killmb", return 0 (cmd not handled here)
    return 0;
}

// kill all minibash processes running on different terminals
int handle_killallmb_command(const char *cmd_line)
{
    // if no command is given, do nothing
    if (cmd_line == NULL)
    {
        return 0;
    }
    // check whether user typed exactly "killallmb" or not
    if (strcmp(cmd_line, "killallmb") != 0)
    {
        return 0;
    }

    int pipe_file_descriptors[2]; // store pipe fds

    // create pipe so child can send pids to parent
    if (pipe(pipe_file_descriptors) == -1)
    {
        perror("pipe");
        return 1;
    }

    // create child process here
    pid_t child_process_id = fork();

    if (child_process_id < 0)
    {
        perror("fork");
        close(pipe_file_descriptors[0]);
        close(pipe_file_descriptors[1]);
        return 1;
    }

    // run child process
    if (child_process_id == 0)
    {
        // child process writes into pipe, so close read end
        close(pipe_file_descriptors[0]);

        // send stdout of pgrep into pipe
        if (dup2(pipe_file_descriptors[1], STDOUT_FILENO) == -1)
        {
            perror("dup2");
            close(pipe_file_descriptors[1]);
            return 1;
        }

        // no longer need original write end after dup2
        close(pipe_file_descriptors[1]);

        // child process runs pgrep to find all minibash process ids under owner
        execlp("pgrep", "pgrep", "-u", getenv("USER"), "-x", program_name, NULL);

        // if execlp fails
        perror("execlp");
        return 1;
    }

    // parent process reads from pipe, so close write end
    close(pipe_file_descriptors[1]);

    // get current minibash process id
    pid_t current_minibash_pid = getpid();

    // open a pipe, run pgrep and read all minibash process ids
    FILE *minibash_pid_pipe_stream = fdopen(pipe_file_descriptors[0], "r");

    if (minibash_pid_pipe_stream == NULL)
    {
        perror("fdopen"); // prints error message
        close(pipe_file_descriptors[0]);
        waitpid(child_process_id, NULL, 0);
        return 1;
    }

    char process_id_buffer[64]; // declare variable to store process id

    // read each pid returned by pgrep from above code
    while (fgets(process_id_buffer, sizeof(process_id_buffer), minibash_pid_pipe_stream) != NULL)
    {
        pid_t found_process_pid = (pid_t)atoi(process_id_buffer);
        // skip the invalid pid
        if (found_process_pid <= 0)
        {
            continue;
        }
        // do not kill current minibash yet
        if (found_process_pid == current_minibash_pid)
        {
            continue;
        }
        // kill all other minibash processes running on different terminals
        if (kill(found_process_pid, SIGKILL) == -1)
        {
            perror("kill");
        }
    }

    // close minibash_pid_pipe_stream pipe
    fclose(minibash_pid_pipe_stream);

    // wait for child process running pgrep
    waitpid(child_process_id, NULL, 0);

    // now kill current minibash last
    kill(current_minibash_pid, SIGKILL);

    return 1;
}
// used to get the base name of the program exluding './' in the name
char *get_base_name(char *path)
{
    // find the last '/' in the given path
    char *last_slash = strrchr(path, '/');

    // if there is no '/' in the path string
    if (last_slash == NULL)
    {
        // it means the input is already just a file name
        return path;
    }
    // if '/' is found, return the part after the last '/'
    // (i.e, skip '/' and return only the file name)
    return last_slash + 1;
}