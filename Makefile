NAME = ircserv 
BONUS_NAME = ircbot

CXX = c++

CFLAGS =  -Wall -Wextra -Werror -std=c++98 -I inc

SRC_DIR = src
OBJ_DIR = obj

SRC = 	src/Channel.cpp\
		src/Client.cpp\
		src/cmd_channel.cpp\
		src/cmd_message.cpp\
		src/cmd_oper.cpp\
		src/cmd_register.cpp\
		src/Dispatch.cpp\
		src/main.cpp\
		src/Replies.cpp\
		src/server.cpp\
		src/Signal.cpp\
		src/Utils.cpp

BONUS_SRC = src/Bot.cpp\
			src/Signal.cpp\
			src/Utils.cpp

OBJ := $(SRC:src/%.cpp=$(OBJ_DIR)/%.o)
BONUS_OBJ := $(BONUS_SRC:src/%.cpp=$(OBJ_DIR)/%.o)

all : $(NAME)

$(NAME): $(OBJ)
	$(CXX) $(CFLAGS) $(OBJ) -o $(NAME)

bonus: $(BONUS_NAME)

$(BONUS_NAME): $(BONUS_OBJ)
	$(CXX) $(CFLAGS) $(BONUS_OBJ) -o $(BONUS_NAME)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	mkdir -p $(@D)
	$(CXX) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJ_DIR)

fclean: clean
	rm -rf $(NAME) $(BONUS_NAME)

re: fclean 
	make all

.PHONY: all clean fclean re