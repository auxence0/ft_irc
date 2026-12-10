#include <iostream>
#include <sstream>
#include <ctime>
#include <cstdlib>
#include <string>
#include <csignal>
#include <cstring>
#include <stdexcept>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include "../inc/Utils.hpp"


volatile	sig_atomic_t	g_signal_status = 0;

void	handle_signal(int sig) {
	(void)sig;
	g_signal_status = 1;
}

void	init_signal() {
	struct sigaction	sig;

	std::memset(&sig, 0, sizeof(sig));
	sigemptyset(&sig.sa_mask);
	sig.sa_handler = handle_signal;
	sig.sa_flags = 0;
	sigaction(SIGINT, &sig, NULL);
}

void	sendcmd(int fd, std::string msg) {
	if (msg.empty())
		return;
	msg += "\r\n";
	send(fd, msg.c_str(), msg.size(), 0);
}

void	handlePrivmsg(int botSocket, std::string const &line, std::time_t startTime) {
	if (line.empty())
		return;
	size_t posSetter = line.find("!");
	size_t posCommand = line.find(" PRIVMSG ");
	size_t posText = line.find(":", posCommand);
	if (posSetter == std::string::npos || posCommand == std::string::npos || posText == std::string::npos ||
		posSetter > posCommand || posText <= posCommand + 10)
		return;
	std::string	setter = line.substr(1, posSetter - 1);
	std::string	target = line.substr(posCommand + 9, (posText - 1) - (posCommand + 9));
	std::string	text = line.substr(posText + 1);
	if (text.empty() || text[0] != '!')
		return;
	std::string	replyTo = setter;
	if (target[0] == '#')
		replyTo = target;
	std::string	cmd;
	std::istringstream	iss(text);
	if (!(iss >> cmd))
		return;
	std::string	answer;
	if (cmd == "!help")
		answer = "!help (list commands), !time (current date and time), !flip (heads or tails), !uptime (bot uptime).";
	else if (cmd == "!time") {
		std::time_t t = std::time(NULL);
		char mbstr[100];
		struct std::tm *date = std::localtime(&t);
		if (!date)
			return;
		if (std::strftime(mbstr, sizeof(mbstr), "[%Y%m%d_%H%M%S] ", date))
			answer = mbstr;
	}
	else if (cmd == "!flip") {
		if (std::rand() % 2 == 0)
			answer = "heads";
		else
			answer = "tails";
	}
	else if (cmd == "!uptime") {
		std:: time_t	timeBot = std::time(NULL) - startTime;
		answer = "Uptime: " + toString(timeBot) + "s";
	}
	if (answer.empty())
		return;
	sendcmd(botSocket ,"PRIVMSG " + replyTo + " :" + answer);
	
}

void	bot(in_addr_t ip, int port, std::string const &password, std::string const &channel) {
	int	botSocket = socket(AF_INET, SOCK_STREAM, 0);
	if (botSocket == -1)
		throw std::runtime_error("Error create socket");
	struct sockaddr_in	serv_addr;
	std::memset(&serv_addr, 0, sizeof(serv_addr));
	serv_addr.sin_family = AF_INET;
	serv_addr.sin_addr.s_addr = ip;
	serv_addr.sin_port = htons(port);
	 if (connect(botSocket, reinterpret_cast<struct sockaddr*>(&serv_addr), sizeof(serv_addr)) < 0) {
	 	close (botSocket);
		throw std::runtime_error("Error connect");
	}
	sendcmd(botSocket, "PASS " + password);
	sendcmd(botSocket, "NICK ircbot");
	sendcmd(botSocket, "USER ircbot 0 * :Bot IRC");
	std::string	recvBuffer;
	char	read_buffer[512];
	std::time_t	timeBot	= std::time(NULL);
	while(g_signal_status == 0) {
		ssize_t	bytes_read = recv(botSocket, read_buffer, sizeof(read_buffer) - 1, 0);
		if (bytes_read == -1) {
			if (g_signal_status == 1)
				break;
			close(botSocket);
			throw std::runtime_error("Error: recv failed()");
		}
		if (bytes_read == 0)
			break;
		recvBuffer.append(read_buffer, bytes_read);
		size_t	pos = 0;
		while (1) {
			pos = recvBuffer.find("\r\n");
			if (pos == std::string::npos)
				break;
			std::string	line = recvBuffer.substr(0, pos);
			recvBuffer.erase(0, pos + 2);
			if (line.find(" 001 ") != std::string::npos)
				sendcmd(botSocket, "JOIN " + channel);
			if (line.compare(0, 5, "PING ") == 0)
				sendcmd(botSocket, "PONG " + line.substr(5));
			if (line.find(" PRIVMSG ") != std::string::npos)
				handlePrivmsg(botSocket, line, timeBot);
		}
	}
	if (g_signal_status == 1)
		sendcmd(botSocket, "QUIT :bye");
	close(botSocket);
}

int	main (int argc, char **argv) {
	if (argc < 4 || argc > 5) {
		std::cerr << "./ircbot <ip> <port> <password>\n";
		return 1;
	}
	std::string host = argv[1];
	if (host == "localhost")
		host = "127.0.0.1";
	in_addr_t	ip = inet_addr(host.c_str());
	if (ip == INADDR_NONE) {
		std::cerr << "./ircbot <ip> <port> <password>\n";
		return 1;
	}
	std::istringstream	iss(argv[2]);
	long	port = 0;
	if (!((iss >> port) && iss.eof() && port > 0 && port <= 65535)) {
		std::cerr << "Bad usage port: [1, 65535]\n";
		return 1;
	}
	std::string	password = argv[3];
	if (password.empty()) {
		std::cerr << "./ircbot <ip> <port> <password>\n";
		return 1;
	}
	std::string channel = "#bot";
	if (argc == 5){
		channel = argv[4];
		if (argv[4] != NULL && argv[4][0] != '#')
			channel.insert(0, "#");
	}
	if (channel.empty() || (channel.size() == 1 && channel[0] == '#')) {
		std::cerr << "./ircbot <ip> <port> <password>\n";
		return 1;
	}
	std::srand(std::time(NULL));
	init_signal();
	try {
		bot(ip, port, password, channel);
	}
	catch(std::exception &e) {
		std::cerr << e.what() << "\n";
		return 1;
	}
	return 0;
}