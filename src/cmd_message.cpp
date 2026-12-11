#include "Command.hpp"

static void	handlePrivmsgNotice(server &serv, Client &client, Message const &msg, bool isNotice) {
	if (msg.para.empty()) {
		if(!isNotice)
			serv.sendTo(client, ERR_NORECIPIENT(client.getNickname(), msg.command));
		return;
	}
	if (msg.para.size() < 2 || msg.para[1].empty()) {
		if(!isNotice)
			serv.sendTo(client, ERR_NOTEXTTOSEND(client.getNickname()));
		return;
	}
	std::string	cmd = isNotice ? "NOTICE" : "PRIVMSG";
	std::vector<std::string>	clients = split(msg.para[0], ',');
	for(size_t i = 0; i < clients.size(); i++) {
		if (clients[i].empty())
			continue;
		if (clients[i][0] == '#') {
			Channel	*currentChannel = serv.getChannel(clients[i]);
			if (!currentChannel) {
				if(!isNotice)
					serv.sendTo(client, ERR_NOSUCHNICK(client.getNickname(), clients[i]));
				continue;
			}
			if (!currentChannel->isMember(&client)) {
				if(!isNotice)
					serv.sendTo(client, ERR_CANNOTSENDTOCHAN(client.getNickname(), currentChannel->getName()));
				continue;
			}
			std::string	message = ":" + client.getPrefix() + " " + cmd + " " + currentChannel->getName() + " :" + msg.para[1];
			broadcast(message, currentChannel, &client);
		}
		else {
			Client	*target = serv.getClientNickname(clients[i]);
			if (!target) {
				if(!isNotice)
					serv.sendTo(client, ERR_NOSUCHNICK(client.getNickname(), clients[i]));
				continue;
			}
			target->enqueue(":" + client.getPrefix() + " " + cmd + " " + target->getNickname() + " :" + msg.para[1]);
		}
	}
}

void	cmd_privmsg(server &serv, Client &client, Message const &msg) {
	handlePrivmsgNotice(serv, client, msg, false);
}

void	cmd_notice(server &serv, Client &client, Message const &msg) {
	handlePrivmsgNotice(serv, client, msg, true);
}
