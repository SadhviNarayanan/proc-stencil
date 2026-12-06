#include "input.h"

#include "util/memset.h"
#include "util/string.h"

#include <stdlib.h> // for malloc, realloc, free only!

/*
 * Initialize string parsing attributes for an input
 */
void userinput_init() {
    // start from an empty buffer with nothing parsed out of it yet
    memset(input_buffer, 0, BUFFER_SIZE);
    input_length = 0;
    tokens = NULL;
    num_tokens = 0;
}

/*
 * Free memory and reset values for next iteration through
 */
void userinput_reset() {
    // each token points into the command string rather than owning its own
    // allocation, so only the array of pointers is ours to free
    if (tokens != NULL) {
        free(tokens);
    }
    userinput_init();
}

/*
 * Clean up the attributes from input parsing
 */
void userinput_cleanup() {
    // a reset already releases everything we allocated
    userinput_reset();
}

/*
 * Receive a user input through the string "buf" and return a "cleaned" version
 * of the same string. This means no extra or trailing whitespace in the string
 * with a null-character terminating the string (e.g., '\0'). The user input
 * string will terminate upon receiving a newline character ('\n') as this will
 * signify the end of the command.
 *
 * The cleaning happens in place, so *command is expected to be the same buffer
 * that holds user_input. This is safe because the clean string is never longer
 * than the input: the write index never runs ahead of the read index.
 *
 * @param user_input: the (messy) user input string
 * @param strlen: the length of the user input string (to avoid buffer
 *                overflow!)
 * @param command: a pointer to the newly created string (likely a pointer to
 *                 be dereferenced created on the callers stack), this is how
 *                 the clean string is returned to the caller
 * @returns: the length of the clean input string on success, else -1
 */
long handle_user_input(const char *user_input, long strlen, char **command) {
    // empty inputs, then don't do any processing
    if (user_input == NULL || command == NULL || *command == NULL || strlen < 0) {
        return -1;
    }

    long start_index = 0; // where we read from in user_input
    long length = 0;      // where we write to in *command

    // skip past leading whitespace to real non space character
    while (start_index < strlen && (user_input[start_index] == ' ' || user_input[start_index] == '\t') && user_input[start_index] != '\n') {
        start_index++;
    }

    // copy over valid new character into the output command buffer
    while (start_index < strlen && user_input[start_index] != '\n') {
        if  ((user_input[start_index] != ' ' && user_input[start_index] != '\t') ||
             (length != 0 && (*command)[length - 1] != ' ' && (*command)[length - 1] != '\t')) {
            // *command = realloc(*command, sizeof(char) * (length + 1));
            (*command)[length] = user_input[start_index];
            length++;
        }
        start_index++;
    }

    // remove any trailing whitespace
    if (length != 0 && ((*command)[length - 1] == ' ' || (*command)[length - 1] == '\t')) {
        length--;
        (*command)[length] = '\0';
    } else {
        // make room for the null terminator at the end of the string
        *command = realloc(*command, sizeof(char) * (length + 1));
        (*command)[length] = '\0';
    }

    return length;
}

/*
 * Transform a clean user string into an array of tokens. The array should end
 * with a NULL token to indicate the end of the array.
 *
 * @param str: the clean input string to tokenize
 * @param strlen: the length of the input string (to avoid buffer overflow!)
 * @param tokens: a pointer to the array of tokens to be created, this is how
 *                the tokens will be returned to the caller
 * @returns: the number of tokens created on success, else -1
 */
long tokenize_input(char *str, long strlen, char ***tokens) {
    if (str == NULL || tokens == NULL || strlen < 0) {
        return -1;
    }

    long token_count = 0;
    long start_index = 0;

    while (start_index < strlen) {
        if(str[start_index] != ' ' && str[start_index] != '\t' && str[start_index] != '\0') {
            // start of a token: grow the array by one and point the new entry into str rather than copying the characters out
            (*tokens) = realloc(*tokens, sizeof(char *) * (token_count + 1));
            (*tokens)[token_count] = &str[start_index];
            token_count++;

            // go till end of the current token
            while (start_index < strlen && str[start_index] != ' ' && str[start_index] != '\t' && str[start_index] != '\0') {
                start_index++;
            }

            // null terminator ending
            if (start_index < strlen) {
                str[start_index] = '\0';
                start_index++;
            }
        } else {
            // skip whitespace between tokens
            start_index++;
        }
    }
    (*tokens) = realloc(*tokens, sizeof(char *) * (token_count + 1));
    (*tokens)[token_count] = NULL;
    return token_count;
}


