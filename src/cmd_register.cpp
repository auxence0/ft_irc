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
	std::istringstream	iss(msg.substr(4));
	std::string			nickname;

	iss >> std::ws;
	std::getline(iss, nickname);
	nickname = ircTolower(nickname);
	bool	has_nickname = false;
	for (size_t i = 1; i < pollfds.size(); ++i) {
		if (clients[i].getNickname() == nickname) {
			has_nickname = true;
			break ;
		}
	}
	if (has_nickname == false)
		client.setNickname(nickname);
	else
		std::cerr << "Error: nickname already taken\n";
}


void	cmd_user(server &serv, Client &client, Message const &msg);
void	cmd_cap(server &serv, Client &client, Message const &msg);
void	cmd_quit(server &serv, Client &client, Message const &msg);