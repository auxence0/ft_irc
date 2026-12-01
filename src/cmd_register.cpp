# include "../inc/Command.hpp"

/// @brief Verification du mot de passe entre par le client
void	cmd_pass(server &serv, Client &client, Message const &msg) {
	if (client.hasPass() == true)
		return ;
	if (msg.para.size() != 1)
		return ;
	if (msg.para[0] == serv.getPassword())
		client.setPass(true);
}

/// @brief Changer le nickname si il n'est pas utilise
void	cmd_nick(server &serv, Client &client, Message const &msg) {
	if (msg.para.size() != 1)
		return ;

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
		std::cerr << "Error: nickname already taken\n";
}


void	cmd_user(server &serv, Client &client, Message const &msg);
void	cmd_cap(server &serv, Client &client, Message const &msg);
void	cmd_quit(server &serv, Client &client, Message const &msg);