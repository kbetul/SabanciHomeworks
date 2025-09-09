#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>

void generate_prefix(char *prefix, int depth) {
    for (int i = 0; i < depth * 3; i++) {
        prefix[i] = '-';
    }
    prefix[depth * 3] = '>';
    prefix[depth * 3 + 1] = ' ';
    prefix[depth * 3 + 2] = '\0';
}

int execute_child(const char* program, int num1, int num2) {
    int pipe_in[2], pipe_out[2];
    if (pipe(pipe_in) != 0 || pipe(pipe_out) != 0) {
        perror("pipe creation failed");
        exit(EXIT_FAILURE);
    }

    pid_t pid = fork();
    if (pid == 0) { // Child process
        // Redirect stdin to read from pipe_in[0]
        close(pipe_in[1]);  // Close the write end of the input pipe
        dup2(pipe_in[0], STDIN_FILENO);  // Use the read end of the input pipe as STDIN
        close(pipe_in[0]);  // Close the original read end

        // Redirect stdout to write to pipe_out[1]
        close(pipe_out[0]);  // Close the read end of the output pipe
        dup2(pipe_out[1], STDOUT_FILENO);  // Use the write end of the output pipe as STDOUT
        close(pipe_out[1]);  // Close the original write end

        execlp(program, program, NULL);
        perror("execlp failed");
        exit(EXIT_FAILURE);
    } else if (pid > 0) { // Parent process
        close(pipe_in[0]);  // Close the read end of the input pipe
        FILE *fp = fdopen(pipe_in[1], "w");
        if (fp == NULL) {
            perror("fdopen failed");
            exit(EXIT_FAILURE);
        }

        // Write both num1 and num2 to the pipe as expected by the child programs
        fprintf(fp, "%d\n%d\n", num1, num2);
        fclose(fp);  // Close the write end after writing

        close(pipe_out[1]);  // Close the write end of the output pipe

        // Read the result from the child
        FILE *fp_out = fdopen(pipe_out[0], "r");
        if (fp_out == NULL) {
            perror("fdopen failed");
            exit(EXIT_FAILURE);
        }

        int result;
        if (fscanf(fp_out, "%d", &result) != 1) {
            perror("fscanf failed");
            exit(EXIT_FAILURE);
        }
        fclose(fp_out);  // Close the read end after reading

        int status;
        wait(&status);  // Wait for the child to finish

        if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
            fprintf(stderr, "Child process did not exit correctly\n");
            exit(EXIT_FAILURE);
        }

        return result;
    } else {
        perror("fork failed");
        exit(EXIT_FAILURE);
    }
}

int treePipe(int num1, int curDepth, int maxDepth, int lr) {
    char prefix[1024];
    generate_prefix(prefix, curDepth);

    if (curDepth == maxDepth) {  // if leaf node
        printf("%sCurrent depth: %d, lr: %d\n", prefix, curDepth, lr);
        printf("%sMy num1 is: %d\n", prefix, num1);
        int result;
        if (lr == 0) {
            result = execute_child("./pl", num1, 1);  
        } else {
            result = execute_child("./pr", num1, 1); 
        }
        printf("%sMy result is: %d\n", prefix, result);
        return result;
    }
    if (curDepth > 0)
        printf("%sCurrent depth: %d, lr: %d\n", prefix, curDepth, lr);

    int leftResult = treePipe(num1, curDepth + 1, maxDepth, 0); 
    printf("%sMy num1 is: %d\n", prefix, leftResult);

    int rightResult = treePipe(leftResult, curDepth + 1, maxDepth, 1);
    //printf("%sMy num1 is: %d\n", prefix, rightResult);

    printf("%sCurrent depth: %d, lr: %d, my num1: %d, my num2: %d\n", prefix, curDepth, lr, leftResult, rightResult);
    int result = (lr == 0) ? leftResult + rightResult : leftResult * rightResult;
    printf("%sMy result is: %d\n", prefix, result);

    return result;
}

int main(int argc, char *argv[]) {
    if (argc != 4) {
        fprintf(stderr, "Usage: %s <current depth> <max depth> <lr>\n", argv[0]);
        return EXIT_FAILURE;
    }

    int curDepth = atoi(argv[1]);
    int maxDepth = atoi(argv[2]);
    int lr = atoi(argv[3]);

    int num1 = 0;
    printf("> Current depth: 0, lr: 0 \n");

    if (curDepth == 0) {
        printf("Please enter num1 for the root: ");
        scanf("%d", &num1);
    }

    int finalResult = treePipe(num1, curDepth, maxDepth, lr);
    printf("The final result is: %d\n", finalResult);

    return EXIT_SUCCESS;
}
