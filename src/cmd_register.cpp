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
	if (msg.para.size() != 1)
		return client.enqueue(ERR_NEEDMOREPARAMS(client.getNickname(), msg.command));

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
	if (client.isRegistered())
		return client.enqueue(ERR_ALREADYREGISTERED(client.getNickname()));
	if (msg.para.size() < 4)
		return client.enqueue(ERR_NEEDMOREPARAMS(client.getNickname(), msg.command));
	client.setUsername(msg.para[0]);
	client.setRealname(msg.para[3]);
	client.checkRegistered();
}

void	cmd_cap(server &serv, Client &client, Message const &msg) {
	if (msg.para.empty() || (msg.para.size() == 1 && msg.para[0] == "REQ"))
		return client.enqueue(ERR_NEEDMOREPARAMS(client.getNickname(), msg.command));

	if (msg.para[0] == "LS") {
		if (client.getNickname() != "")
			client.enqueue(":server CAP " + client.getNickname() + " LS:");
		client.enqueue(":server CAP * LS:");
		client.setCapNegotiate(true);
	}
	else if (msg.para[0] == "END") {
		client.setCapNegotiate(false);
		client.checkRegistered();
	}
}


void	cmd_quit(server &serv, Client &client, Message const &msg);