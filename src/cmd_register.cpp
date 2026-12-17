# include "../inc/Command.hpp"

/// @brief Verification du mot de passe entre par le client
void	cmd_pass(server &serv, Client &client, Message const &msg) {
	if (client.hasPass() || client.isRegistered())
		return client.enqueue(ERR_ALREADYREGISTERED(client.getNickname()));
	if (msg.para.size() != 1)
		return client.enqueue(ERR_NEEDMOREPARAMS(client.getNickname(), msg.command));
	if (msg.para[0] == serv.getPassword())
		client.setPass(true);
	else
		client.enqueue(ERR_PASSWDMISMATCH(client.getNickname()));
	client.checkRegistered();
}

/// @brief Changer le nickname si il n'est pas utilise
void	cmd_nick(server &serv, Client &client, Message const &msg) {
	if (msg.para.empty())
		return client.enqueue(ERR_NONICKNAMEGIVEN(client.getNickname()));
	if (msg.para.size() != 1)
		return client.enqueue(ERR_NEEDMOREPARAMS(client.getNickname(), msg.command));

	const std::string& nick = msg.para[0];
	const std::string special_char = "-[]\\`^{}_|";

	if (nick.empty() || nick.size() > 9)
		return client.enqueue(ERR_ERRONEUSNICKNAME(client.getNickname(), msg.para[0]));
	if (!isalpha(nick[0]) && special_char.find(nick[0]) == std::string::npos)
		return client.enqueue(ERR_ERRONEUSNICKNAME(client.getNickname(), msg.para[0]));
	for (size_t i = 1; i < nick.size(); ++i) {
		if (!isalnum(nick[i]) && special_char.find(nick[i]) == std::string::npos)
			return client.enqueue(ERR_ERRONEUSNICKNAME(client.getNickname(), msg.para[0]));
	}

	std::string								nickname = ircTolower(msg.para[0]);
	bool									has_nickname = false;
	const std::map<int, Client>&			clients = serv.getClients();
	std::map<int, Client>::const_iterator	it = clients.begin();

	while (it != clients.end()) {
		if (ircTolower(it->second.getNickname()) == nickname) {
			has_nickname = true;
			break ;
		}
		++it;
	}
	if (has_nickname == false)
		client.setNickname(msg.para[0]);
	else
		client.enqueue(ERR_NICKNAMEINUSE(client.getNickname(), msg.para[0]));
	if (!client.isRegistered())
		client.checkRegistered();
}


void	cmd_user(server &serv, Client &client, Message const &msg) {
	(void)serv;
	if (client.isRegistered())
		return client.enqueue(ERR_ALREADYREGISTERED(client.getNickname()));
	if (msg.para.size() < 4)
		return client.enqueue(ERR_NEEDMOREPARAMS(client.getNickname(), msg.command));

	for (size_t i = 0; i < msg.para[0].size(); ++i) {
		if (std::string(" @").find(msg.para[0][i]) != std::string::npos && isascii(msg.para[0][i]))
			return client.enqueue(ERR_NEEDMOREPARAMS(client.getNickname(), msg.command));
	}

	client.setUsername(msg.para[0]);
	client.setRealname(msg.para[3]);
	client.checkRegistered();
}

void	cmd_cap(server &serv, Client &client, Message const &msg) {
	(void)serv;
	if (msg.para.empty() || (msg.para.size() == 1 && msg.para[0] == "REQ"))
		return client.enqueue(ERR_NEEDMOREPARAMS(client.getNickname(), msg.command));

	std::string	para_1;
	std::string	nickname;
	msg.para.size() > 1 ? para_1 = msg.para[1] : para_1;
	client.getNickname() != "" ? nickname = client.getNickname() : nickname = "*";

	if (msg.para[0] == "LS") {
		client.enqueue(":server CAP " + nickname + " LS :");
		client.setCapNegotiate(true);
	}
	else if (msg.para[0] == "LIST") {
		client.enqueue(":server CAP " + nickname + " LIST :");
	}
	else if (msg.para[0] == "REQ") {
		client.enqueue(":server CAP " + nickname + " NACK :" + para_1);
	}
	else if (msg.para[0] == "END") {
		client.setCapNegotiate(false);
		client.checkRegistered();
	}
	else
		return client.enqueue(ERR_INVALIDCAPCMD(client.getNickname(), msg.para[0]));
}

void	cmd_quit(server &serv, Client &client, Message const &msg) {
	(void)serv;
	if (msg.para.empty())
		client.setQuitMsg("Client Quit");
	else
		client.setQuitMsg(msg.para[0]);
	client.setToDisconnect(true);
}

void	cmd_ping(server &serv, Client &client, Message const &msg) {
	(void)serv;
	if (msg.para.empty()) {
		client.enqueue(ERR_NOORIGIN(client.getNickname()));
	}
	else {
		client.enqueue(":ircserv PONG server :" + msg.para[0]);
	}
}
