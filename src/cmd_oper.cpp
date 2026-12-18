#include "../inc/Command.hpp"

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

static std::string	updateMode(bool adding, char mode, char &lastsign) {
	std::string	modes;
	char sign = adding ? '+' : '-';
	if (lastsign != sign) {
		modes += sign;
		lastsign = sign;
	}
	modes += mode;
	return modes;
}

void	cmd_mode(server &serv, Client &client, Message const &msg) {
	if (msg.para.empty()) {
		client.enqueue(ERR_NEEDMOREPARAMS(client.getNickname(), msg.command));
		return;
	}
	if (!msg.para[0].empty() && msg.para[0][0] != '#') {
		Client	*target = serv.getClientNickname(msg.para[0]);
		if (!target)
			return;
		if(target->getNickname() == client.getNickname())
			return;
		client.enqueue(ERR_USERSDONTMATCH(client.getNickname()));
		return;
	}
	Channel	*channel = serv.getChannel(msg.para[0]);
	if (!channel) {
		client.enqueue(ERR_NOSUCHCHANNEL(client.getNickname(), msg.para[0]));
		return;
	}
	if (msg.para.size() == 1) {
		client.enqueue(RPL_CHANNELMODEIS(client.getNickname(), channel->getName(), channel->getModeString()));
		return;
	}
	if (msg.para.size() >= 2) {
		if (!channel->isMember(&client)) {
			client.enqueue(ERR_NOTONCHANNEL(client.getNickname(), channel->getName()));
			return;
		}
		if (!channel->isOperator(&client)) {
			client.enqueue(ERR_CHANOPRIVSNEEDED(client.getNickname(), channel->getName()));
			return;
		}
		bool	adding = true;
		size_t	paramIdx = 2;
		std::string	modes;
		std::string	params;
		char lastsign = '\0';
		for(size_t i = 0; i < msg.para[1].size(); i++) {
			char	c = msg.para[1][i];

			switch (c) {
				case '+':
					adding = true;
					break;
				case '-' :
					adding = false;
					break;
				case 'i':
					if (adding != channel->getInviteOnly()) {
						channel->setInviteOnly(adding);
						modes += updateMode(adding, c, lastsign);
					}
					break;
				case 't':
					if (adding != channel->getTopicLocked()) {
						channel->setTopicLocked(adding);
						modes += updateMode(adding, c, lastsign);
					}
					break;
				case 'k':
					if (adding) {
						if (paramIdx < msg.para.size()) {
							channel->setKey(msg.para[paramIdx]);
							params += " " + msg.para[paramIdx];
							paramIdx++;
							modes += updateMode(adding, c, lastsign);
						}
						else
							client.enqueue(ERR_NEEDMOREPARAMS(client.getNickname(), msg.command));
					}
					else {
						if (!channel->getKey().empty()) {
							channel->setKey("");
							modes += updateMode(adding, c, lastsign);
						}
					}
					break;
				case 'o': {
					if (paramIdx >= msg.para.size()) {
						client.enqueue(ERR_NEEDMOREPARAMS(client.getNickname(), msg.command));
						break;
					}
					Client	*target = serv.getClientNickname(msg.para[paramIdx]);
					std::string	targetName = msg.para[paramIdx];
					paramIdx++;
					if (!target) {
						client.enqueue(ERR_NOSUCHNICK(client.getNickname(), targetName));
						break;
					}
					if (!channel->isMember(target)) {
						client.enqueue(ERR_USERNOTINCHANNEL(client.getNickname(), target->getNickname(), channel->getName()));
						break;
					}
					if (adding != channel->isOperator(target)) {
						if (adding)
							channel->promote(target);
						else
							channel->demote(target);
						params += " " + target->getNickname();
						modes += updateMode(adding, c, lastsign);
					}
				}
				break;
				case 'l':
					if (adding) {
						if (paramIdx < msg.para.size()) {
							std::istringstream	iss(msg.para[paramIdx]);
							long	limit = 0;
							if ((iss >> limit) && iss.eof() && limit > 0 && static_cast<size_t>(limit) != channel->getLimit()) {
								channel->setLimit(static_cast<size_t>(limit));
								params += " " + msg.para[paramIdx];
								modes += updateMode(adding, c, lastsign);
							}
							paramIdx++;
						}
						else
							client.enqueue(ERR_NEEDMOREPARAMS(client.getNickname(), msg.command));
					}
					else {
						if (channel->getLimit() != 0) {
							channel->setLimit(0);
							modes += updateMode(adding, c, lastsign);
						}
					}
					break;
				default:
					client.enqueue(ERR_UNKNOWNMODE(client.getNickname(), std::string(1, msg.para[1][i])));
					break;
			}
		}
		if (modes.empty())
			return;
		std::string	message = ":" + client.getPrefix() + " MODE " + channel->getName() + " " + modes + params;
		broadcast(message, channel, NULL);
	}
}
