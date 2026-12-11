# include "../inc/Command.hpp"

/// @brief Verification du mot de passe entre par le client
void	cmd_pass(server &serv, Client &client, Message const &msg) {
	if (client.hasPass() || client.isRegistered())
		return serv.sendTo(client, ERR_ALREADYREGISTERED(client.getNickname()));
	if (msg.para.size() != 1)
		return serv.sendTo(client, ERR_NEEDMOREPARAMS(client.getNickname(), msg.command));
	if (msg.para[0] == serv.getPassword())
		client.setPass(true);
	else
		serv.sendTo(client, ERR_PASSWDMISMATCH(client.getNickname()));
	client.checkRegistered();
}

/// @brief Changer le nickname si il n'est pas utilise
void	cmd_nick(server &serv, Client &client, Message const &msg) {
	if (msg.para.size() != 1)
		return serv.sendTo(client, ERR_NEEDMOREPARAMS(client.getNickname(), msg.command));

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
		serv.sendTo(client, ERR_NICKNAMEINUSE(client.getNickname(), msg.para[0]));
	if (!client.isRegistered())
		client.checkRegistered();
}


void	cmd_user(server &serv, Client &client, Message const &msg) {
	(void)serv;
	if (client.isRegistered())
		return serv.sendTo(client, ERR_ALREADYREGISTERED(client.getNickname()));
	if (msg.para.size() < 4)
		return serv.sendTo(client, ERR_NEEDMOREPARAMS(client.getNickname(), msg.command));
	client.setUsername(msg.para[0]);
	client.setRealname(msg.para[3]);
	client.checkRegistered();
}

void	cmd_cap(server &serv, Client &client, Message const &msg) {
	(void)serv;
	if (msg.para.empty() || (msg.para.size() == 1 && msg.para[0] == "REQ"))
		return serv.sendTo(client, ERR_NEEDMOREPARAMS(client.getNickname(), msg.command));

	std::string	para_1;
	std::string	nickname;
	msg.para.size() > 1 ? para_1 = msg.para[1] : para_1;
	client.getNickname() != "" ? nickname = client.getNickname() : nickname = "*";

	if (msg.para[0] == "LS") {
		serv.sendTo(client, ":server CAP " + nickname + " LS:");
		client.setCapNegotiate(true);
	}
	else if (msg.para[0] == "LIST") {
		serv.sendTo(client, ":server CAP " + nickname + " LIST:");
	}
	else if (msg.para[0] == "REQ") {
		serv.sendTo(client, ":server CAP " + nickname + " NACK :" + para_1);
	}
	else if (msg.para[0] == "END") {
		client.setCapNegotiate(false);
		client.checkRegistered();
	}
	else
		return serv.sendTo(client, ERR_INVALIDCAPCMD(client.getNickname(), msg.para[0]));
}

void	cmd_quit(server &serv, Client &client, Message const &msg) {
	(void)serv;
	if (msg.para.empty())
		client.setQuitMsg("Client Quit");
	else
		client.setQuitMsg(msg.para[0]);
	client.setToDisconnect(true);
}