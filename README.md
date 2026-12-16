*This project has been created as part of the 42 curriculum by asauvage, hbray, antcamar*

# ft_irc

## Description

`ft_irc` is an IRC (Internet Relay Chat) server written in **C++98**.

The goal of this project is to implement an IRC server capable of handling multiple simultaneous client connections using TCP sockets and I/O multiplexing with `poll()`.

The server allows users to connect through an IRC client, authenticate with a password, register a nickname, join channels and communicate with other users.

The project focuses on network programming, non-blocking I/O, client management, message parsing and the implementation of the IRC protocol.

## Features

### Server

- TCP socket creation and connection handling.
- Multiple simultaneous clients using `poll()`.
- Non-blocking client communication.
- Receive and transmit buffer management.
- IRC message parsing with `\r\n` delimiters.
- Partial message and partial write handling.
- Client registration and password authentication.

### IRC commands

| Command | Description |
|---|---|
| `PASS` | Authenticate with the server password |
| `NICK` | Set or change a nickname |
| `USER` | Register a username |
| `CAP` | Handle basic capability negotiation |
| `QUIT` | Disconnect from the server |
| `JOIN` | Join one or multiple channels |
| `PART` | Leave a channel |
| `PRIVMSG` | Send a private message or channel message |
| `NOTICE` | Send a notice |
| `NAMES` | List channel members |
| `LIST` | List available channels |
| `TOPIC` | View or change a channel topic |
| `MODE` | View or modify channel modes |
| `KICK` | Remove a user from a channel |
| `INVITE` | Invite a user to a channel |

### Channel modes

| Mode | Description |
|---|---|
| `+i` / `-i` | Enable or disable invite-only mode |
| `+t` / `-t` | Restrict topic changes to channel operators |
| `+k` / `-k` | Set or remove a channel password |
| `+o` / `-o` | Grant or remove channel operator privileges |
| `+l` / `-l` | Set or remove the maximum number of channel members |

### Bonus: IRC Bot

The project also includes an IRC bot.

| Command | Description |
|---|---|
| `!help` | Display available bot commands |
| `!time` | Display the current date and time |
| `!flip` | Flip a coin |
| `!uptime` | Display the bot's uptime |

The bot automatically joins its configured channel after connecting.

## Instructions

### Requirements

- Linux or macOS.
- A C++ compiler supporting C++98.
- `make`.

### Installation

Clone the repository:

```bash
git clone https://github.com/auxence0/ft_irc.git
cd ft_irc
```

### Compilation

Build the IRC server:

```bash
make
```

Build the bonus bot:

```bash
make bonus
```

Additional Makefile commands:

```bash
make clean   # Remove object files
make fclean  # Remove object files and executables
make re      # Rebuild the project
```

### Execution

Start the server with a port and a password:

```bash
./ircserv <port> <password>
```

Example:

```bash
./ircserv 6667 mypassword
```

The server listens on the specified port and requires clients to authenticate using the configured password.

### Connecting to the server

You can connect using an IRC client such as HexChat or WeeChat.

For a quick local test, use Netcat:

```bash
nc 127.0.0.1 6667
```

Register with the server:

```irc
PASS mypassword
NICK alice
USER alice 0 * :Alice
```

Once registered, you can start using IRC commands:

```irc
JOIN #42
PRIVMSG #42 :Hello everyone!
```

### Running the bot

In another terminal:

```bash
./ircbot <ip> <port> <password> [channel]
```

Example:

```bash
./ircbot 127.0.0.1 6667 mypassword #42
```

If no channel is specified, the bot joins `#bot`.

### Channel administration example

Create a channel:

```irc
JOIN #42
```

Set a channel password:

```irc
MODE #42 +k secret
```

Enable invite-only mode:

```irc
MODE #42 +i
```

Restrict topic changes to operators:

```irc
MODE #42 +t
```

Give operator privileges to another member:

```irc
MODE #42 +o alice
```

Change the channel topic:

```irc
TOPIC #42 :Welcome to the channel!
```

## Project structure

```text
ft_irc/
├── inc/              # Header files
├── src/              # Source files
│   ├── Channel.cpp
│   ├── Client.cpp
│   ├── Dispatch.cpp
│   ├── Replies.cpp
│   ├── Signal.cpp
│   ├── Utils.cpp
│   ├── server.cpp
│   ├── cmd_channel.cpp
│   ├── cmd_message.cpp
│   ├── cmd_oper.cpp
│   ├── cmd_register.cpp
│   ├── main.cpp
│   └── Bot.cpp
├── Makefile
└── README.md
```

## Resources

The following resources were used to understand the IRC protocol and implement the networking components:

### Documentation and references

- [RFC 1459 – Internet Relay Chat Protocol](https://datatracker.ietf.org/doc/html/rfc1459) — Original IRC protocol specification.
- [RFC 2812 – Internet Relay Chat: Client Protocol](https://datatracker.ietf.org/doc/html/rfc2812) — IRC client commands, messages and replies.
- [Beej's Guide to Network Programming](https://beej.us/guide/bgnet/) — Introduction to TCP sockets and network programming.
- [Linux manual pages](https://man7.org/linux/man-pages/) — System call documentation, particularly `socket()`, `bind()`, `listen()`, `accept()`, `poll()`, `recv()` and `send()`.
- [C++ Reference](https://en.cppreference.com/w/cpp.html) — C++ standard library documentation.

### AI usage

AI tools, including ChatGPT, were used as an assistance tool throughout the development process.

Their use was mainly focused on:

- **Learning and understanding:** Explaining networking concepts such as TCP sockets, `poll()`, non-blocking I/O, buffers and the IRC protocol.
- **Debugging assistance:** Helping understand compiler errors, unexpected behavior and potential implementation issues.
- **Code review:** Discussing implementation choices, identifying potential edge cases and checking the behavior of IRC commands.
- **Documentation:** Assisting with the writing and organization of this README.

AI was used as a learning and development aid. The implementation, integration, testing and final validation of the project were carried out by the project team.

---

**42 Project — ft_irc**