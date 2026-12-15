#pragma once

# include <poll.h>
# include <vector>
# include <map> 
# include <iostream>
# include <map>
# include <sstream>
# include <poll.h>
# include <sys/socket.h>
# include <netinet/in.h>
# include <arpa/inet.h>
# include <fcntl.h>
# include <unistd.h>
# include "../inc/Client.hpp"
# include "../inc/Channel.hpp"
# include "../inc/Utils.hpp"
# include "../inc/Command.hpp"

class	server {
	public:
		server(int port, const std::string& passwrd);
		~server();
		void	run();
		std::map<std::string, Channel*> const	&getChannels() const;
		Channel*								getChannel(std::string const &channelName);
		void									quitAllChannel(Client *client);
		Channel*								createChannel(std::string const &channelName);
		void									removeChannel(std::string const &channelName);
		Client*									getClientNickname(std::string const &nickName);
		const std::string&						getPassword();
		const std::vector<pollfd>&				getPollfds();
		const std::map<int, Client>&			getClients();
		void									disconnectClient();
		void									enablePollOut(int fd);
		void									disablePollOut(int fd);
		void									sendTo(Client &client, const std::string& msg);
		void									updatePollout();

		private:
		server( const server& obj );
		server&	operator=( const server& rhs );
		server();
		void							new_client();
		void							readData(Client& client);
		void							writeData(Client& client);
		void							handleCommand(const std::string& msg, Client& client);
		int								port_;
		std::string						password_;
		int								serverSocket_;
		std::vector<pollfd>				pollfds_;
		std::map<int, Client>			clients_;
        std::map<std::string, Channel*>	channels_;
		std::set<int>					fd_toDisconnect_;	
};