#include <linux/module.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/device.h>
#include <linux/random.h>

#define DEVICE_NAME "fourinarow"
#define CLASS_NAME  "fourinarow_class"
#define BOARD_SIZE  8

static int major_number;
static struct class *fourinarow_class = NULL;
static struct device *fourinarow_device = NULL;

static char board[BOARD_SIZE][BOARD_SIZE];
static char current_player;
static int game_active = 0;
static char response[1024];
static size_t response_len = 0;
static char player_color;

static ssize_t device_read(struct file *, char __user *, size_t, loff_t *);
static ssize_t device_write(struct file *, const char __user *, size_t, loff_t *);

static struct file_operations fops = {
    .read = device_read,
    .write = device_write,
};

static char *fourinarow_devnode(struct device *dev, umode_t *mode) {
    if (mode) {
        *mode = 0666;
    }
    return NULL;
}

static int check_win(char player) {
    int row;
    int col;

    // Horizontal
    for (row = 0; row < BOARD_SIZE; row++) {
        for (col = 0; col < BOARD_SIZE - 3; col++) {
            if (board[row][col] == player && board[row][col+1] == player &&
                board[row][col+2] == player && board[row][col+3] == player) {
                return 1;
            }
        }
    }
    // Vertical
    for (col = 0; col < BOARD_SIZE; col++) {
        for (row = 0; row < BOARD_SIZE - 3; row++) {
            if (board[row][col] == player && board[row+1][col] == player &&
                board[row+2][col] == player && board[row+3][col] == player) {
                return 1;
            }
        }
    }
    // Diagonal
    for (row = 0; row < BOARD_SIZE - 3; row++) {
        for (col = 0; col < BOARD_SIZE - 3; col++) {
            if (board[row][col] == player && board[row+1][col+1] == player &&
                board[row+2][col+2] == player && board[row+3][col+3] == player) {
                return 1;
            }
        }
    }
    // Diagonal
    for (row = 3; row < BOARD_SIZE; row++) {
        for (col = 0; col < BOARD_SIZE - 3; col++) {
            if (board[row][col] == player && board[row-1][col+1] == player &&
                board[row-2][col+2] == player && board[row-3][col+3] == player) {
                return 1;
            }
        }
    }
    return 0;
}

static int check_tie(void) {
    int col;
    for (col = 0; col < BOARD_SIZE; col++) {
        if (board[BOARD_SIZE-1][col] == '0') {
            return 0;
        }
    }
    return 1;
}

static int __init fourinarow_init(void) {
    int row;
    int col;
    
    major_number = register_chrdev(0, DEVICE_NAME, &fops);
    if (major_number < 0) {
        printk(KERN_ALERT "fourinarow: failed to register a major number\n");
        return major_number;
    }

    fourinarow_class = class_create(THIS_MODULE, CLASS_NAME);
    if (IS_ERR(fourinarow_class)) {
        unregister_chrdev(major_number, DEVICE_NAME);
        printk(KERN_ALERT "fourinarow: failed to create class\n");
        return PTR_ERR(fourinarow_class);
    }

    fourinarow_class->devnode = fourinarow_devnode;

    fourinarow_device = device_create(fourinarow_class, NULL, MKDEV(major_number, 0), NULL, DEVICE_NAME);
    if (IS_ERR(fourinarow_device)) {
        class_destroy(fourinarow_class);
        unregister_chrdev(major_number, DEVICE_NAME);
        printk(KERN_ALERT "fourinarow: failed to create device\n");
        return PTR_ERR(fourinarow_device);
    }

    for (row = 0; row < BOARD_SIZE; row++) {
        for (col = 0; col < BOARD_SIZE; col++) {
            board[row][col] = '0';
        }
    }
    current_player = 'Y';
    game_active = 0;
    response_len = 0;

    printk(KERN_INFO "fourinarow: module loaded\n");
    return 0;
}

static void __exit fourinarow_exit(void) {
    printk(KERN_INFO "fourinarow: starting cleanup\n");

    if (fourinarow_device) {
        device_destroy(fourinarow_class, MKDEV(major_number, 0));
    }
    if (fourinarow_class) {
        class_destroy(fourinarow_class);
    }
    if (major_number >= 0) {
        unregister_chrdev(major_number, DEVICE_NAME);
    }

    printk(KERN_INFO "fourinarow: module unloaded successfully\n");
}

static ssize_t device_read(struct file *file, char __user *buffer, size_t len, loff_t *offset) {
    size_t to_copy;

    if (*offset >= response_len) {
        return 0;
    }

    if (len < response_len - *offset) {
        to_copy = len;
    } else {
        to_copy = response_len - *offset;
    }

    if (copy_to_user(buffer, response + *offset, to_copy)) {
        return -EFAULT;
    }

    *offset += to_copy;
    return to_copy;
}

static ssize_t device_write(struct file *file, const char __user *buffer, size_t len, loff_t *offset) {
    char command[10];
    int row;
    int col;

    if (len > 9) {
        return -EINVAL;
    }

    if (copy_from_user(command, buffer, len)) {
        return -EFAULT;
    }

    command[len] = '\0';

    if (strncmp(command, "RESET ", 6) == 0 && len >= 8) {
        char player = command[6];
        if (player == 'Y' || player == 'R') {
            for (row = 0; row < BOARD_SIZE; row++) {
                for (col = 0; col < BOARD_SIZE; col++) {
                    board[row][col] = '0';
                }
            }
            player_color = player;
            current_player = 'Y';
            game_active = 1;
            strcpy(response, "OK\n");
            response_len = 3;
        } else {
            strcpy(response, "INVALID\n");
            response_len = 8;
        }
    } else if (strcmp(command, "BOARD\n") == 0) {
        response_len = 0;
        for (row = BOARD_SIZE - 1; row >= 0; row--) {
            for (col = 0; col < BOARD_SIZE; col++) {
                response[response_len] = board[row][col];
                response_len++;
            }
            response[response_len] = '\n';
            response_len++;
        }
        response[response_len] = '\0';
    } else if (strncmp(command, "DROPC ", 6) == 0 && len >= 8) {
        if (game_active != 1) {
            strcpy(response, "NOGAME\n");
            response_len = 7;
        } else if (current_player != player_color) {
            strcpy(response, "OOT\n");
            response_len = 4;
        } else {
            char col_char = command[6];
            if (col_char >= 'A' && col_char <= 'H') {
                col = col_char - 'A';
            } else {
                col = -1;
            }

            if (col < 0 || col >= BOARD_SIZE) {
                strcpy(response, "INVALID\n");
                response_len = 8;
            } else {
                for (row = 0; row < BOARD_SIZE; row++) {
                    if (board[row][col] == '0') {
                        break;
                    }
                }
                if (row == BOARD_SIZE) {
                    strcpy(response, "FULL\n");
                    response_len = 5;
                } else {
                    board[row][col] = player_color;
                    if (check_win(player_color)) {
                        strcpy(response, "WIN\n");
                        response_len = 4;
                        game_active = 2;
                    } else if (check_tie()) {
                        strcpy(response, "TIE\n");
                        response_len = 4;
                        game_active = 2;
                    } else {
                        strcpy(response, "OK\n");
                        response_len = 3;
                        
                        if (current_player == 'Y') {
                            current_player = 'R';
                        } else {
                            current_player = 'Y';
                        }
                    }
                }
            }
        }
    } else if (strcmp(command, "CTURN\n") == 0) {
        if (game_active != 1) {
            strcpy(response, "NOGAME\n");
            response_len = 7;
        } else if (current_player == player_color) {
            strcpy(response, "OOT\n");
            response_len = 4;
        } else {
            char computer_color;
            if (player_color == 'Y') {
                computer_color = 'R';
            } else {
                computer_color = 'Y';
            }

            col = get_random_u32() % BOARD_SIZE;
            while (board[BOARD_SIZE-1][col] != '0') {
                col = get_random_u32() % BOARD_SIZE;
            }

            for (row = 0; row < BOARD_SIZE; row++) {
                if (board[row][col] == '0') {
                    break;
                }
            }

            board[row][col] = computer_color;

            if (check_win(computer_color)) {
                strcpy(response, "LOSE\n");
                response_len = 5;
                game_active = 2;
            } else if (check_tie()) {
                strcpy(response, "TIE\n");
                response_len = 4;
                game_active = 2;
            } else {
                strcpy(response, "OK\n");
                response_len = 3;
                current_player = player_color;
            }
        }
    } else {
        strcpy(response, "UNKNOWN\n");
        response_len = 8;
    }
    return len;
}

module_init(fourinarow_init);
module_exit(fourinarow_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Jackson Bowler");
MODULE_DESCRIPTION("Connect Four Game as a Linux Kernel Module");