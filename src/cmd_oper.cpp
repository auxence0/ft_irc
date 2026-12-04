#include "Command.hpp"

void	cmd_kick(server &serv, Client &client, Message const &msg) {
	if (msg.para.size() < 2) {
		client.enqueue(ERR_NEEDMOREPARAMS(client.getNickname(), msg.command));
		return;
	}
	Channel	*channel = serv.getChannel(msg.para[0]);
	if (!channel) {
		client.enqueue(ERR_NOSUCHCHANNEL(client.getNickname(), msg.para[0]));
		return;
	}
	if (!channel->isMember(&client)) {
		client.enqueue(ERR_NOTONCHANNEL(client.getNickname(), channel->getName()));
		return;
	}
	if (!channel->isOperator(&client)) {
		client.enqueue(ERR_CHANOPRIVSNEEDED(client.getNickname(), channel->getName()));
		return;
	}
	std::string	reasonKick = client.getNickname();
	if (msg.para.size() >= 3 && !msg.para[2].empty())
		reasonKick = msg.para[2];
	std::vector<std::string>	clients = split(msg.para[1], ',');
	for(size_t i = 0; i < clients.size(); i++) {
		Client	*target = serv.getClientNickname(clients[i]);
		if (!target) {
			client.enqueue(ERR_NOSUCHNICK(client.getNickname(), clients[i]));
			continue;
		}
		if (!channel->isMember(target)) {
			client.enqueue(ERR_USERNOTINCHANNEL(client.getNickname(), target->getNickname(), channel->getName()));
			continue;
		}
		std::string	message = ":" + client.getPrefix() + " KICK " + channel->getName() + " " + target->getNickname() + " :" + reasonKick;
		broadcast(message, channel, NULL);
		channel->removeMember(target);
		if (channel->isEmpty()) {
			serv.removeChannel(channel->getName());
			return;
		}
	}	
}

void	cmd_invite(server &serv, Client &client, Message const &msg) {
	if (msg.para.size() < 2) {
		client.enqueue(ERR_NEEDMOREPARAMS(client.getNickname(),msg.command));
		return;
	}
	Channel	*channel = serv.getChannel(msg.para[1]);
	if (!channel) {
		client.enqueue(ERR_NOSUCHCHANNEL(client.getNickname(), msg.para[1]));
		return;
	}
	if (!channel->isMember(&client)) {
		client.enqueue(ERR_NOTONCHANNEL(client.getNickname(), channel->getName()));
		return;
	}
	if (channel->getInviteOnly() && !channel->isOperator(&client)) {
		client.enqueue(ERR_CHANOPRIVSNEEDED(client.getNickname(), channel->getName()));
		return;
	}
	Client	*target = serv.getClientNickname(msg.para[0]);
	if (!target) {
		client.enqueue(ERR_NOSUCHNICK(client.getNickname(), msg.para[0]));
		return;
	}
	if (channel->isMember(target)) {
		client.enqueue(ERR_USERONCHANNEL(client.getNickname(), target->getNickname(), channel->getName()));
		return;
	}
	channel->invite(target);
	client.enqueue(RPL_INVITING(client.getNickname(), target->getNickname(), channel->getName()));
	target->enqueue(":" + client.getPrefix() + " INVITE " + target->getNickname() + " " + channel->getName());
}

void	cmd_mode(server &serv, Client &client, Message const &msg) {

}
