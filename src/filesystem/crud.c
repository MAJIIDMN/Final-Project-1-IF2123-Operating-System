#include <stdint.h>
#include <stdbool.h>
#include "header/stdlib/string.h"
#include "header/text/framebuffer.h"
#include "header/driver/keyboard.h"

// Simple filesystem configuration
#define MAX_FILES 50
#define MAX_FILENAME 32
#define MAX_FILE_CONTENT 256
#define MAX_PATH_LENGTH 256

// File structure
struct SimpleFile {
    bool is_used;
    bool is_directory;
    char name[MAX_FILENAME];
    char content[MAX_FILE_CONTENT];
    char parent_path[MAX_PATH_LENGTH];
};

// Global filesystem state
static struct SimpleFile files[MAX_FILES];
static bool fs_initialized = false;
static char current_path[MAX_PATH_LENGTH] = "/";

// Shell state
#define MAX_COMMAND_LENGTH 80
static char command_buffer[MAX_COMMAND_LENGTH];
static uint8_t command_pos = 0;

// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================

// Custom string functions to avoid conflicts
int simple_strcmp(const char *str1, const char *str2) {
    while (*str1 && (*str1 == *str2)) {
        str1++;
        str2++;
    }
    return *(unsigned char*)str1 - *(unsigned char*)str2;
}

void simple_strcpy(char *dest, const char *src) {
    while (*src) {
        *dest = *src;
        dest++;
        src++;
    }
    *dest = '\0';
}

int simple_strlen(const char *str) {
    int len = 0;
    while (str[len] != '\0') len++;
    return len;
}

// ============================================================================
// FILESYSTEM INITIALIZATION
// ============================================================================

void init_simple_filesystem() {
    if (fs_initialized) return;
    
    // Clear all files
    for (int i = 0; i < MAX_FILES; i++) {
        files[i].is_used = false;
        files[i].is_directory = false;
        files[i].name[0] = '\0';
        files[i].content[0] = '\0';
        files[i].parent_path[0] = '\0';
    }
    
    // Set initial path to root
    simple_strcpy(current_path, "/");
    fs_initialized = true;
}

// ============================================================================
// CRUD OPERATIONS
// ============================================================================

int8_t simple_create_directory(const char *dirname) {
    init_simple_filesystem();
    
    // Check if directory already exists in current path
    for (int i = 0; i < MAX_FILES; i++) {
        if (files[i].is_used && files[i].is_directory &&
            simple_strcmp(files[i].name, dirname) == 0 && 
            simple_strcmp(files[i].parent_path, current_path) == 0) {
            return 1; // Already exists
        }
    }
    
    // Find empty slot
    for (int i = 0; i < MAX_FILES; i++) {
        if (!files[i].is_used) {
            files[i].is_used = true;
            files[i].is_directory = true;
            simple_strcpy(files[i].name, dirname);
            files[i].content[0] = '\0';
            simple_strcpy(files[i].parent_path, current_path);
            return 0; // Success
        }
    }
    
    return 2; // No space available
}

int8_t simple_create_file(const char *filename, const char *content) {
    init_simple_filesystem();
    
    // Check if file already exists in current path
    for (int i = 0; i < MAX_FILES; i++) {
        if (files[i].is_used && !files[i].is_directory &&
            simple_strcmp(files[i].name, filename) == 0 && 
            simple_strcmp(files[i].parent_path, current_path) == 0) {
            return 1; // Already exists
        }
    }
    
    // Find empty slot
    for (int i = 0; i < MAX_FILES; i++) {
        if (!files[i].is_used) {
            files[i].is_used = true;
            files[i].is_directory = false;
            simple_strcpy(files[i].name, filename);
            simple_strcpy(files[i].content, content);
            simple_strcpy(files[i].parent_path, current_path);
            return 0; // Success
        }
    }
    
    return 2; // No space available
}

int8_t simple_list_directory(char *buffer, uint32_t buffer_size) {
    init_simple_filesystem();
    
    buffer[0] = '\0'; // Clear buffer
    int pos = 0;
    
    // List all files and directories in current path
    for (int i = 0; i < MAX_FILES; i++) {
        if (files[i].is_used && simple_strcmp(files[i].parent_path, current_path) == 0) {
            // Add type prefix
            if (files[i].is_directory) {
                buffer[pos++] = 'd';
                buffer[pos++] = ' ';
            } else {
                buffer[pos++] = 'f';
                buffer[pos++] = ' ';
            }
            
            // Add name
            const char *name = files[i].name;
            while (*name && pos < (int)buffer_size - 2) {
                buffer[pos++] = *name;
                name++;
            }
            
            buffer[pos++] = '\n';
            if (pos >= (int)buffer_size - 1) break;
        }
    }
    
    buffer[pos] = '\0';
    return 0; // Success
}

int8_t simple_delete_file(const char *filename) {
    init_simple_filesystem();
    
    for (int i = 0; i < MAX_FILES; i++) {
        if (files[i].is_used && !files[i].is_directory && 
            simple_strcmp(files[i].name, filename) == 0 &&
            simple_strcmp(files[i].parent_path, current_path) == 0) {
            files[i].is_used = false;
            return 0; // Success
        }
    }
    
    return 1; // Not found
}

int8_t simple_delete_directory(const char *dirname) {
    init_simple_filesystem();
    
    // Check if directory is empty first
    char target_path[MAX_PATH_LENGTH];
    if (simple_strcmp(current_path, "/") == 0) {
        target_path[0] = '/';
        simple_strcpy(target_path + 1, dirname);
        simple_strcpy(target_path + 1 + simple_strlen(dirname), "/");
    } else {
        simple_strcpy(target_path, current_path);
        simple_strcpy(target_path + simple_strlen(current_path), dirname);
        simple_strcpy(target_path + simple_strlen(current_path) + simple_strlen(dirname), "/");
    }
    
    // Check if directory has contents
    for (int i = 0; i < MAX_FILES; i++) {
        if (files[i].is_used && simple_strcmp(files[i].parent_path, target_path) == 0) {
            return 2; // Directory not empty
        }
    }
    
    // Delete the directory
    for (int i = 0; i < MAX_FILES; i++) {
        if (files[i].is_used && files[i].is_directory && 
            simple_strcmp(files[i].name, dirname) == 0 &&
            simple_strcmp(files[i].parent_path, current_path) == 0) {
            files[i].is_used = false;
            return 0; // Success
        }
    }
    
    return 1; // Not found
}

int8_t simple_read_file(const char *filename, char *buffer, uint32_t buffer_size) {
    init_simple_filesystem();
    
    for (int i = 0; i < MAX_FILES; i++) {
        if (files[i].is_used && !files[i].is_directory && 
            simple_strcmp(files[i].name, filename) == 0 &&
            simple_strcmp(files[i].parent_path, current_path) == 0) {
            
            // Copy content to buffer
            int j = 0;
            while (files[i].content[j] && j < (int)buffer_size - 1) {
                buffer[j] = files[i].content[j];
                j++;
            }
            buffer[j] = '\0';
            return 0; // Success
        }
    }
    
    return 1; // Not found
}

int8_t simple_change_directory(const char *dirname) {
    init_simple_filesystem();
    
    // Handle special cases
    if (simple_strcmp(dirname, ".") == 0) {
        return 0; // Stay in current directory
    }
    
    if (simple_strcmp(dirname, "..") == 0) {
        // Go to parent directory
        if (simple_strcmp(current_path, "/") == 0) {
            return 0; // Already at root
        }
        
        // Find last slash and truncate
        int len = simple_strlen(current_path);
        if (len > 1) {
            len--; // Skip trailing slash if any
            while (len > 0 && current_path[len] != '/') {
                len--;
            }
            if (len == 0) {
                simple_strcpy(current_path, "/");
            } else {
                current_path[len + 1] = '\0';
            }
        }
        return 0;
    }
    
    if (simple_strcmp(dirname, "/") == 0) {
        simple_strcpy(current_path, "/");
        return 0;
    }
    
    // Look for directory in current path
    for (int i = 0; i < MAX_FILES; i++) {
        if (files[i].is_used && files[i].is_directory &&
            simple_strcmp(files[i].name, dirname) == 0 && 
            simple_strcmp(files[i].parent_path, current_path) == 0) {
            
            // Build new path
            if (simple_strcmp(current_path, "/") == 0) {
                current_path[0] = '/';
                simple_strcpy(current_path + 1, dirname);
                simple_strcpy(current_path + 1 + simple_strlen(dirname), "/");
            } else {
                int pos = simple_strlen(current_path);
                simple_strcpy(current_path + pos, dirname);
                simple_strcpy(current_path + pos + simple_strlen(dirname), "/");
            }
            return 0; // Success
        }
    }
    
    return 1; // Directory not found
}

const char* simple_get_current_path() {
    init_simple_filesystem();
    return current_path;
}

// ============================================================================
// SHELL INTERFACE
// ============================================================================

// Helper functions for shell
bool str_equals(const char *str1, const char *str2, uint8_t len) {
    for (uint8_t i = 0; i < len; i++) {
        if (str1[i] != str2[i]) return false;
        if (str1[i] == '\0') return true;
    }
    return str1[len] == '\0' && str2[len] == '\0';
}

uint8_t str_length(const char *str) {
    uint8_t len = 0;
    while (str[len] != '\0' && len < 255) len++;
    return len;
}

int find_space(const char *str, uint8_t start) {
    for (uint8_t i = start; i < MAX_COMMAND_LENGTH && str[i] != '\0'; i++) {
        if (str[i] == ' ') return i;
    }
    return -1;
}

void shell_print(const char *text, int *row, int *col) {
    while (*text) {
        if (*text == '\n') {
            (*row)++;
            *col = 0;
            if (*row >= FRAMEBUFFER_HEIGHT) {
                framebuffer_clear();
                *row = 0;
            }
        } else {
            framebuffer_write(*row, *col, *text, 0xF, 0);
            (*col)++;
            if (*col >= FRAMEBUFFER_WIDTH) {
                (*row)++;
                *col = 0;
                if (*row >= FRAMEBUFFER_HEIGHT) {
                    framebuffer_clear();
                    *row = 0;
                }
            }
        }
        text++;
    }
    framebuffer_set_cursor(*row, *col);
}

// Execute shell commands
void execute_command(const char *cmd, int *row, int *col) {
    if (command_pos == 0) return;
    
    if ((cmd[0] == 'l' && cmd[1] == 's' && (cmd[2] == '\0' || cmd[2] == ' '))) {
        char buffer[1024];
        int8_t result = simple_list_directory(buffer, sizeof(buffer));
        
        if (result == 0) {
            shell_print("Directory contents:\n", row, col);
            if (buffer[0] == '\0') {
                shell_print("  (empty)\n", row, col);
            } else {
                shell_print(buffer, row, col);
            }
        } else {
            shell_print("Error reading directory\n", row, col);
        }
        
    } else if (cmd[0] == 'c' && cmd[1] == 'a' && cmd[2] == 't' && cmd[3] == ' ') {
        int space_pos = find_space(cmd, 0);
        if (space_pos > 0 && space_pos < command_pos - 1) {
            char filename[MAX_FILENAME];
            uint8_t name_len = 0;
            
            for (uint8_t i = space_pos + 1; i < command_pos && name_len < MAX_FILENAME - 1; i++) {
                filename[name_len++] = cmd[i];
            }
            filename[name_len] = '\0';
            
            char buffer[512];
            int8_t result = simple_read_file(filename, buffer, sizeof(buffer));
            if (result == 0) {
                buffer[sizeof(buffer) - 1] = '\0';
                shell_print(buffer, row, col);
                shell_print("\n", row, col);
            } else {
                shell_print("Error reading file or file not found\n", row, col);
            }
        } else {
            shell_print("Usage: cat <filename>\n", row, col);
        }
        
    } else if (cmd[0] == 'm' && cmd[1] == 'k' && cmd[2] == 'd' && cmd[3] == 'i' && cmd[4] == 'r' && cmd[5] == ' ') {
        int space_pos = find_space(cmd, 0);
        if (space_pos > 0 && space_pos < command_pos - 1) {
            char dirname[MAX_FILENAME];
            uint8_t name_len = 0;
            
            for (uint8_t i = space_pos + 1; i < command_pos && name_len < MAX_FILENAME - 1; i++) {
                dirname[name_len++] = cmd[i];
            }
            dirname[name_len] = '\0';
            
            int8_t result = simple_create_directory(dirname);
            if (result == 0) {
                shell_print("Directory created successfully\n", row, col);
            } else if (result == 1) {
                shell_print("Directory already exists\n", row, col);
            } else {
                shell_print("Error creating directory\n", row, col);
            }
        } else {
            shell_print("Usage: mkdir <dirname>\n", row, col);
        }
        
    } else if (cmd[0] == 't' && cmd[1] == 'o' && cmd[2] == 'u' && cmd[3] == 'c' && cmd[4] == 'h' && cmd[5] == ' ') {
        int space_pos = find_space(cmd, 0);
        if (space_pos > 0 && space_pos < command_pos - 1) {
            char filename[MAX_FILENAME];
            uint8_t name_len = 0;
            
            for (uint8_t i = space_pos + 1; i < command_pos && name_len < MAX_FILENAME - 1; i++) {
                filename[name_len++] = cmd[i];
            }
            filename[name_len] = '\0';
            
            int8_t result = simple_create_file(filename, "");
            if (result == 0) {
                shell_print("File created successfully\n", row, col);
            } else if (result == 1) {
                shell_print("File already exists\n", row, col);
            } else {
                shell_print("Error creating file\n", row, col);
            }
        } else {
            shell_print("Usage: touch <filename>\n", row, col);
        }
        
    } else if (cmd[0] == 'r' && cmd[1] == 'm' && cmd[2] == ' ') {
        int space_pos = find_space(cmd, 0);
        if (space_pos > 0 && space_pos < command_pos - 1) {
            char filename[MAX_FILENAME];
            uint8_t name_len = 0;
            
            for (uint8_t i = space_pos + 1; i < command_pos && name_len < MAX_FILENAME - 1; i++) {
                filename[name_len++] = cmd[i];
            }
            filename[name_len] = '\0';
            
            int8_t result = simple_delete_file(filename);
            if (result == 0) {
                shell_print("File deleted successfully\n", row, col);
            } else {
                shell_print("File not found\n", row, col);
            }
        } else {
            shell_print("Usage: rm <filename>\n", row, col);
        }
        
    } else if (cmd[0] == 'r' && cmd[1] == 'm' && cmd[2] == 'd' && cmd[3] == 'i' && cmd[4] == 'r' && cmd[5] == ' ') {
        int space_pos = find_space(cmd, 0);
        if (space_pos > 0 && space_pos < command_pos - 1) {
            char dirname[MAX_FILENAME];
            uint8_t name_len = 0;
            
            for (uint8_t i = space_pos + 1; i < command_pos && name_len < MAX_FILENAME - 1; i++) {
                dirname[name_len++] = cmd[i];
            }
            dirname[name_len] = '\0';
            
            int8_t result = simple_delete_directory(dirname);
            if (result == 0) {
                shell_print("Directory deleted successfully\n", row, col);
            } else if (result == 1) {
                shell_print("Directory not found\n", row, col);
            } else if (result == 2) {
                shell_print("Directory not empty\n", row, col);
            } else {
                shell_print("Error deleting directory\n", row, col);
            }
        } else {
            shell_print("Usage: rmdir <dirname>\n", row, col);
        }
        
    } else if (cmd[0] == 'c' && cmd[1] == 'd' && (cmd[2] == '\0' || cmd[2] == ' ')) {
        if (cmd[2] == '\0') {
            int8_t result = simple_change_directory("/");
            if (result == 0) {
                shell_print("Changed to root directory\n", row, col);
            } else {
                shell_print("Error changing directory\n", row, col);
            }
        } else {
            int space_pos = find_space(cmd, 0);
            if (space_pos > 0 && space_pos < command_pos - 1) {
                char dirname[MAX_FILENAME];
                uint8_t name_len = 0;
                
                for (uint8_t i = space_pos + 1; i < command_pos && name_len < MAX_FILENAME - 1; i++) {
                    dirname[name_len++] = cmd[i];
                }
                dirname[name_len] = '\0';
                
                int8_t result = simple_change_directory(dirname);
                if (result == 0) {
                    shell_print("Changed to: ", row, col);
                    shell_print(simple_get_current_path(), row, col);
                    shell_print("\n", row, col);
                } else {
                    shell_print("Directory not found\n", row, col);
                }
            } else {
                shell_print("Usage: cd [directory]\n", row, col);
            }
        }
        
    } else if (cmd[0] == 'p' && cmd[1] == 'w' && cmd[2] == 'd' && (cmd[3] == '\0' || cmd[3] == ' ')) {
        shell_print(simple_get_current_path(), row, col);
        shell_print("\n", row, col);
        
    } else if (cmd[0] == 'h' && cmd[1] == 'e' && cmd[2] == 'l' && cmd[3] == 'p' && (cmd[4] == '\0' || cmd[4] == ' ')) {
        shell_print("Simple CRUD OS - Available commands:\n", row, col);
        shell_print("  ls          - List directory contents\n", row, col);
        shell_print("  cd [dir]    - Change directory (., .., /, or name)\n", row, col);
        shell_print("  pwd         - Print current directory\n", row, col);
        shell_print("  cat <file>  - Display file contents\n", row, col);
        shell_print("  mkdir <dir> - Create directory\n", row, col);
        shell_print("  touch <file>- Create empty file\n", row, col);
        shell_print("  rm <file>   - Delete file\n", row, col);
        shell_print("  rmdir <dir> - Delete empty directory\n", row, col);
        shell_print("  help        - Show this help\n", row, col);
        shell_print("  clear       - Clear screen\n", row, col);
        
    } else if (cmd[0] == 'c' && cmd[1] == 'l' && cmd[2] == 'e' && cmd[3] == 'a' && cmd[4] == 'r' && (cmd[5] == '\0' || cmd[5] == ' ')) {
        framebuffer_clear();
        *row = 0;
        *col = 0;
        
    } else {
        shell_print("Unknown command: ", row, col);
        shell_print(cmd, row, col);
        shell_print("\n", row, col);
        shell_print("Type 'help' for available commands\n", row, col);
    }
}

// Handle shell input
void handle_shell_input(char c, int *row, int *col) {
    if (c == '\n') {
        command_buffer[command_pos] = '\0';
        shell_print("\n", row, col);
        
        if (command_pos > 0) {
            execute_command(command_buffer, row, col);
        }
        
        command_pos = 0;
        memset(command_buffer, 0, MAX_COMMAND_LENGTH);
        
        // Show prompt with current path
        shell_print(simple_get_current_path(), row, col);
        shell_print("$ ", row, col);
        
    } else if (c == '\b') {
        if (command_pos > 0) {
            command_pos--;
            command_buffer[command_pos] = '\0';
            
            if (*col > 0) {
                (*col)--;
                framebuffer_write(*row, *col, ' ', 0xF, 0);
            }
            framebuffer_set_cursor(*row, *col);
        }
        
    } else if (c >= 32 && c <= 126) {
        if (command_pos < MAX_COMMAND_LENGTH - 1) {
            command_buffer[command_pos] = c;
            command_pos++;
            
            framebuffer_write(*row, *col, c, 0xF, 0);
            (*col)++;
            if (*col >= FRAMEBUFFER_WIDTH) {
                (*row)++;
                *col = 0;
                if (*row >= FRAMEBUFFER_HEIGHT) {
                    framebuffer_clear();
                    *row = 0;
                }
            }
            framebuffer_set_cursor(*row, *col);
        }
    }
}

// Initialize shell and filesystem
void init_crud_shell(int *row, int *col) {
    // Initialize filesystem
    init_simple_filesystem();
    
    // Clear command buffer
    memset(command_buffer, 0, MAX_COMMAND_LENGTH);
    command_pos = 0;
    
    // Show welcome message
    shell_print("CRUD OS v2.0 - Single File Implementation\n", row, col);
    shell_print("=======================================\n", row, col);
    shell_print("Type 'help' for available commands\n\n", row, col);
    shell_print(simple_get_current_path(), row, col);
    shell_print("$ ", row, col);
}