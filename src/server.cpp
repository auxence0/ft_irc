# include "../inc/server.hpp"
# include "../inc/Utils.hpp"
# include "../inc/Command.hpp"
# include "../inc/Signal.hpp"

/// @brief initialisation du server
server::server(int port, const std::string& password): port_(port), password_(password) {
	serverSocket_ = socket(AF_INET, SOCK_STREAM, 0);
	if (serverSocket_ == -1)
		throw	std::runtime_error("Erorr: create socket");

	sockaddr_in	ServerAddr;

	int	flags = fcntl(serverSocket_, F_GETFL, 0);
	if (flags == -1) {
		close(serverSocket_);
		throw	std::runtime_error("Error: fcntl() F_GETFL failed");
	}
	if (fcntl(serverSocket_, F_SETFL, flags | O_NONBLOCK) == -1) {
		close(serverSocket_);
		throw	std::runtime_error("Error: fcntl() F_SETFL failed");
	}

	ServerAddr.sin_family = AF_INET;
	ServerAddr.sin_port = htons(port_);
	ServerAddr.sin_addr.s_addr = INADDR_ANY;
	if (bind(serverSocket_, (struct sockaddr*)&ServerAddr, sizeof(ServerAddr)) == -1) {
		close(serverSocket_);
		throw	std::runtime_error("Error: associate the socket with a local address and a port");
	}
	if (listen(serverSocket_, 21) == -1) {
		close(serverSocket_);
		throw	std::runtime_error("Error: listen()");
	}

	pollfd	servpoll;

	servpoll.fd = serverSocket_;
	servpoll.events = POLLIN;
	servpoll.revents = 0;
	pollfds_.push_back(servpoll);
}

server::~server() {
	for(std::map<std::string, Channel*>::iterator itChannel = channels_.begin(); itChannel != channels_.end(); itChannel++)
		delete itChannel->second;
	channels_.clear();
	for(std::map<int, Client>::iterator itClient = clients_.begin(); itClient != clients_.end(); itClient++)
		close(itClient->first);
	if (serverSocket_ >= 0)
		close(serverSocket_);
}

/// @brief Creation d'un client venant d'etre ajoute 
void	server::new_client() {
	pollfd		new_client;
	sockaddr_in	tmp_sock;
	socklen_t	len_sock = sizeof(tmp_sock);

	new_client.fd = accept(serverSocket_, (struct sockaddr*)&tmp_sock, &len_sock);
	if (new_client.fd == -1)
		return ;

	int	flags = fcntl(new_client.fd, F_GETFL, 0);
	if (flags == -1) {
		std::cerr << "Error: fcntl() F_GETFL failed\n";
		close(new_client.fd);
		return ;
	}
	if (fcntl(new_client.fd, F_SETFL, flags | O_NONBLOCK) == -1) {
		std::cerr << "Error: fcntl() F_SETFL failed\n";
		close(new_client.fd);
		return ;
	}

	new_client.events = POLLIN;
	new_client.revents = 0;
	pollfds_.push_back(new_client);
	char	ip[INET_ADDRSTRLEN];
	inet_ntop(AF_INET, &tmp_sock.sin_addr, ip, INET_ADDRSTRLEN);
	clients_.insert(std::pair<int, Client>(new_client.fd, Client(new_client.fd, ip)));
}

/// @brief Parse une ligne IRC et transmet la commande au dispatcher
void	server::handleCommand(const std::string& msg, Client& client) {
	std::string	cmd;
	std::istringstream	iss(msg);
	Message				struct_msg;

	if (!msg.empty() && msg[0] == ':') {
		iss >> cmd;
		struct_msg.prefix = cmd.substr(1);
	}
	if (iss >> cmd)
		struct_msg.command = cmd;
	while (iss >> cmd) {
		if (cmd[0] == ':') {
			cmd = cmd.substr(1);
			std::string	rest;
			std::getline(iss, rest);
			cmd = cmd + rest;
			struct_msg.para.push_back(cmd);
			break ;
		}
		else
			struct_msg.para.push_back(cmd);
	}
	dispathCommand(*this, client, struct_msg);
}

const std::vector<pollfd>&	server::getPollfds() {
	return pollfds_;
}

const std::map<int, Client>&	server::getClients() {
	return clients_;
}

Channel    *server::getChannel(std::string const &channelName) {
    std::map<std::string, Channel*>::iterator it = this->channels_.find(ircTolower(channelName));
    if (it == this->channels_.end())
        return NULL;
    return it->second;
}

std::map<std::string, Channel*> const &server::getChannels() const {
    return this->channels_;
}

const	std::string&	server::getPassword() {
	return password_;
}

void    server::quitAllChannel(Client *client) {
    if (!client)
        return;
    std::map<std::string, Channel*>::iterator it = channels_.begin();
    while(it != channels_.end()) {
        std::map<std::string, Channel*>::iterator tmp = it;
        it++;
        if (tmp->second->isMember(client)) {
            tmp->second->removeMember(client);
            if (tmp->second->isEmpty())
                this->removeChannel(tmp->first);
        }
    }
}

Channel    *server::createChannel(std::string const &channelName) {
    if (!this->getChannel(channelName)) {
        Channel    *newChannel = new Channel(channelName);
        channels_[ircTolower(channelName)] = newChannel;
        return newChannel;
    }
    return NULL;
}

void    server::removeChannel(std::string const &channelName) {
    std::map<std::string, Channel*>::iterator it = channels_.find(ircTolower(channelName));
    if (it == channels_.end())
        return;
    delete it->second;
    channels_.erase(it);
}

Client    *server::getClientNickname(std::string const &nickName) {    
    if (nickName.empty())
        return NULL;
    for(std::map<int, Client>::iterator    it = clients_.begin(); it != clients_.end(); it++)
        if (ircTolower(it->second.getNickname()) == ircTolower(nickName))
            return &it->second;
    return NULL;
}

void	server::disconnectClient() {

	for (std::set<int>::iterator it = fd_toDisconnect_.begin(); it != fd_toDisconnect_.end(); ++it) {
		std::map<int, Client>::iterator find_it = clients_.find(*it);

		if (find_it == clients_.end())
			continue ;

		Client&	find_client = find_it->second;
		std::set<Client*>	notice_client;

		for (std::map<std::string, Channel*>::iterator it_channel = channels_.begin(); it_channel != channels_.end();) {
			const std::set<Client*>	&members = it_channel->second->getMembers();
			if (members.find(&find_client) != members.end())
				notice_client.insert(members.begin(), members.end());
			it_channel->second->removeMember(&find_client);
			if (it_channel->second->isEmpty()) {
				std::map<std::string, Channel*>::iterator tmp_it_channe = it_channel++;
				removeChannel(tmp_it_channe->first);
			}
			else
				it_channel++;
		}
		notice_client.erase(&find_client);

		std::string	quit_msg = ":" + find_client.getNickname() + "!" + find_client.getUsername() + "@" + find_client.getAddress() + " QUIT :" + find_client.getQuitMsg();
		
		for (std::set<Client*>::iterator it_notice_client = notice_client.begin(); it_notice_client != notice_client.end(); ++it_notice_client) {
			(*it_notice_client)->enqueue(quit_msg);
		}

		for (std::vector<pollfd>::iterator it_pollfd = pollfds_.begin(); it_pollfd != pollfds_.end(); ++it_pollfd) {
			if (it_pollfd->fd == *it) {
				pollfds_.erase(it_pollfd);
				break ;
			}
		}

		close(find_client.getFD());
		clients_.erase(find_it);
	}
}

void	server::enablePollOut(int fd) {
	for (std::vector<pollfd>::iterator it = pollfds_.begin(); it != pollfds_.end(); ++it) {
		if (it->fd == fd) {
			it->events |= POLLOUT;
			break;
		}
	}
}

void	server::disablePollOut(int fd) {
	for (std::vector<pollfd>::iterator it = pollfds_.begin(); it != pollfds_.end(); ++it) {
		if (it->fd == fd) {
			it->events &= ~POLLOUT;
			break;
		}
	}
}

/// @brief Sert a lire les donnees entree et les recuperer via le socket voulu
void	server::readData(Client& client) {
	char	read_buffer[100];
	ssize_t	bytes_read = recv(client.getFD(), read_buffer, 100, 0);
	if (bytes_read == -1)
		return ;
	else if (bytes_read == 0) {
		client.setToDisconnect(true);
		return ;
	}
	std::string&	new_buffer = client.getEntryBuffer();
	if (bytes_read > 0)
		new_buffer.append(read_buffer, bytes_read);
	size_t	find_end_cmd(0);
	while (!client.isToDisconnect()) {
		find_end_cmd = new_buffer.find('\n');
		if (find_end_cmd == std::string::npos)
			return;
		size_t cmd_size = find_end_cmd;
		if (cmd_size > 0 && new_buffer[cmd_size - 1] == '\r')
			--cmd_size;
		handleCommand(new_buffer.substr(0, cmd_size), client);
		new_buffer.erase(0, find_end_cmd + 1);
}
}

void	server::writeData(Client& client) {
	std::string&	buffer = client.getExitBuffer();
	if (buffer.empty()) {
		disablePollOut(client.getFD());
		return ;
	}
	ssize_t	bytes_send = send(client.getFD(), buffer.c_str(), buffer.size(), 0);
	if (bytes_send < 1)
		return ;
	else
		buffer.erase(0, bytes_send);
	if (buffer.empty())
		disablePollOut(client.getFD());
}

void	server::updatePollout() {
	for (std::map<int, Client>::iterator it = clients_.begin(); it != clients_.end(); ++it) {
	    if (!it->second.getExitBuffer().empty())
	        enablePollOut(it->first);
	    else
    	    disablePollOut(it->first);
		}
}

/// @brief boucle principal en attente de donnees par poll()
void	server::run() {
	std::map<int, Client>::iterator it;

	while (g_signal_status == 0) {
		updatePollout();
		if (poll(&pollfds_[0], pollfds_.size(), -1) < 0) {
			if (g_signal_status != 0)
				break;
			throw std::runtime_error("Error: poll()");
		}
		if (pollfds_[0].revents & (POLLERR | POLLNVAL | POLLHUP))
			throw std::runtime_error("Error: server socket failed");
		else if (pollfds_[0].revents & POLLIN)
			new_client();
		for (size_t i = 1; i < pollfds_.size(); ++i) {
			it = clients_.find(pollfds_[i].fd);
			if (it == clients_.end())
				continue;
			if (pollfds_[i].revents & (POLLERR | POLLNVAL))
				it->second.setToDisconnect(true);
			if (it->second.isToDisconnect()) {
				fd_toDisconnect_.insert(it->first);
				continue;
			}
			if (pollfds_[i].revents & (POLLIN | POLLHUP))
				readData(it->second);
			if (it->second.isToDisconnect()) {
				fd_toDisconnect_.insert(it->first);
				continue;
			}
			if (pollfds_[i].revents & POLLOUT)
				writeData(it->second);
			if (it->second.isToDisconnect())
				fd_toDisconnect_.insert(it->first);
		}

		if (!fd_toDisconnect_.empty()) {
			disconnectClient();
			fd_toDisconnect_.clear();
		}
	}
}
