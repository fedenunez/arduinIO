#ifndef ARDUINIO_CONFIG_H
#define ARDUINIO_CONFIG_H

// Maximum number of devices that can be registered
#define MAX_NOF_DEVICES  42

// Maximum number of simultaneous stream connections
#define MAX_NOF_STREAMS  2

// Circular buffer size for telegram parsing
#define BUFFER_LEN  255

// Telegram parsing constants
#define TELEGRAM_ADDRESS_MAX_LENGTH 80
#define ADDRESS_OFFSET 2

// EEPROM constant for Output ON state
#define EEPROM_STATE_ON 201

#endif // ARDUINIO_CONFIG_H
