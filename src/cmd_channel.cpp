#include "Command.hpp"

static bool	verifNameChannel(std::string &str) {
	if (str.empty())
		return false;
	if (str.size() >= 2 && str[0] == '#') {
		if (str.find(' ') != std::string::npos || str.find(',') != std::string::npos || str.find('\a') != std::string::npos)
			return false;
		return true;
	}
	return false;
}

void	broadcast(std::string const &msg, Channel *channel, Client *client) {
	if (!channel)
		return;
	for(std::set<Client*>::const_iterator itMember = channel->getMembers().begin(); itMember != channel->getMembers().end(); itMember++) {
		if ((*itMember) == client)
			continue;
		(*itMember)->enqueue(msg);
	}
}

std::string	stringMembers(Channel *channel) {
	std::string	allMembers;
	if (!channel)
		return std::string();
	for (std::set<Client*>::const_iterator it = channel->getMembers().begin(); it != channel->getMembers().end(); it++) {
		if (!allMembers.empty())
			allMembers += " ";
		if (channel->isOperator(*it))
			allMembers += "@";
		allMembers += (*it)->getNickname();
	}
	return allMembers;
}

void	cmd_join(server &serv, Client &client, Message const &msg) {
	if (msg.para.empty()) {
		serv.sendTo(client, ERR_NEEDMOREPARAMS(client.getNickname(), msg.command));
		return;
	}
	if (msg.para[0] == "0") {
		std::map<std::string, Channel*>::const_iterator it = serv.getChannels().begin();
		while(it != serv.getChannels().end()) {
			if (it->second->isMember(&client)) {
				std::string	message = ":" + client.getPrefix() + " PART " + it->second->getName();
				broadcast(message, it->second, NULL);
			}
			it++;
		}
		serv.quitAllChannel(&client);
		return;
	}
	std::vector<std::string>	channel = split(msg.para[0], ',');
	std::vector<std::string>	key;
	if (msg.para.size() >= 2)
		key = split(msg.para[1], ',');
	for (size_t i = 0; i < channel.size(); i++) {
		std::string	tmp;
		if (i < key.size())
			tmp = key[i];
		if (!verifNameChannel(channel[i])) {
			serv.sendTo(client, ERR_NOSUCHCHANNEL(client.getNickname(),channel[i]));
			continue;
		}
		Channel *currentChannel = serv.getChannel(channel[i]);
		if (!currentChannel) {
			currentChannel = serv.createChannel(channel[i]);
			currentChannel->addMember(&client);
			currentChannel->promote(&client);
		}
		else {
			if (currentChannel->isMember(&client))
				continue;
			if (currentChannel->getInviteOnly() && !currentChannel->isInvited(&client)) {
				serv.sendTo(client, ERR_INVITEONLYCHAN(client.getNickname(), currentChannel->getName()));
				continue;
			}
			if(!currentChannel->getKey().empty() && currentChannel->getKey() != tmp) {
				serv.sendTo(client, ERR_BADCHANNELKEY(client.getNickname(), currentChannel->getName()));
				continue;
			}
			if (currentChannel->isFull()) {
				serv.sendTo(client, ERR_CHANNELISFULL(client.getNickname(), currentChannel->getName()));
				continue;
			}
			currentChannel->addMember(&client);
			currentChannel->removeInvite(&client);
		}
		std::string message = ":" + client.getPrefix() + " JOIN " + currentChannel->getName();
		broadcast(message, currentChannel, NULL);
		if (!currentChannel->getTopic().empty())
			serv.sendTo(client, RPL_TOPIC(client.getNickname(), currentChannel->getName(),currentChannel->getTopic()));
		std::string	allMembers = stringMembers(currentChannel);
		serv.sendTo(client, RPL_NAMREPLY(client.getNickname(), currentChannel->getName(), allMembers));
		serv.sendTo(client, RPL_ENDOFNAMES(client.getNickname(), currentChannel->getName()));
	}
}

void	cmd_part(server &serv, Client &client, Message const &msg) {
	if (msg.para.empty()) {
		serv.sendTo(client, ERR_NEEDMOREPARAMS(client.getNickname(), msg.command));
		return;
	}
	std::vector<std::string>	channel = split(msg.para[0], ',');
	std::string	tmp;
	if (msg.para.size() >= 2)
		tmp = msg.para[1];
	for(std::vector<std::string>::iterator itChannel = channel.begin(); itChannel != channel.end(); itChannel++) {
		Channel	*currentChannel = serv.getChannel(*itChannel);
		if (!currentChannel) {
			serv.sendTo(client, ERR_NOSUCHCHANNEL(client.getNickname(), *itChannel));
			continue;
		}
		if (!currentChannel->isMember(&client)) {
			serv.sendTo(client, ERR_NOTONCHANNEL(client.getNickname(), currentChannel->getName()));
			continue;
		}
		std::string	message = ":" + client.getPrefix() + " PART " + currentChannel->getName();
		if (!tmp.empty())
			message += " :" + tmp; 
		broadcast(message, currentChannel, NULL);
		currentChannel->removeMember(&client);
		if(currentChannel->isEmpty())
			serv.removeChannel(*itChannel);
	}
}

void	cmd_topic(server &serv, Client &client, Message const &msg) {
	if (msg.para.empty()) {
		serv.sendTo(client, ERR_NEEDMOREPARAMS(client.getNickname(), msg.command));
		return;
	}
	Channel	*channel = serv.getChannel(msg.para[0]);
	if (!channel) {
		serv.sendTo(client, ERR_NOSUCHCHANNEL(client.getNickname(), msg.para[0]));
		return;
	}
	if (!channel->isMember(&client)) {
		serv.sendTo(client, ERR_NOTONCHANNEL(client.getNickname(), channel->getName()));
		return;
	}
	if (msg.para.size() == 1) {
		if (channel->getTopic().empty())
			serv.sendTo(client, RPL_NOTOPIC(client.getNickname(), channel->getName()));
		else
			serv.sendTo(client, RPL_TOPIC(client.getNickname(), channel->getName(), channel->getTopic()));
	}
	else if (msg.para.size() >= 2) {
		if (channel->getTopicLocked() && !channel->isOperator(&client)) {
			serv.sendTo(client, ERR_CHANOPRIVSNEEDED(client.getNickname(), channel->getName()));
			return;
		}
		channel->setTopic(msg.para[1], client.getNickname());
		std::string	message = ":" + client.getPrefix() + " TOPIC " + channel->getName() + " :" + msg.para[1];
		broadcast(message, channel, NULL);
	}
}

void	cmd_names(server &serv, Client &client, Message const &msg) {
	if (msg.para.empty()) {
		for(std::map<std::string, Channel*>::const_iterator it = serv.getChannels().begin(); it != serv.getChannels().end(); it++)
			serv.sendTo(client, RPL_NAMREPLY(client.getNickname(), it->second->getName(), stringMembers(it->second)));
		serv.sendTo(client, RPL_ENDOFNAMES(client.getNickname(), "*"));
	}
	else {
		std::vector<std::string>	channel = split(msg.para[0], ',');
		for(size_t i = 0; i < channel.size(); i++) {
			std::string	nameChannel = channel[i];
			Channel	*currentChannel = serv.getChannel(channel[i]);
			if (currentChannel) {
				serv.sendTo(client, RPL_NAMREPLY(client.getNickname(), currentChannel->getName(), stringMembers(currentChannel)));
				nameChannel = currentChannel->getName();
			}
			serv.sendTo(client, RPL_ENDOFNAMES(client.getNickname(),nameChannel));
		}
	}
}

void	cmd_list(server &serv, Client &client, Message const &msg) {
	serv.sendTo(client, RPL_LISTSTART(client.getNickname()));
	if (msg.para.empty()) {
		for(std::map<std::string, Channel*>::const_iterator it = serv.getChannels().begin(); it != serv.getChannels().end(); it++)
			serv.sendTo(client, RPL_LIST(client.getNickname(), it->second->getName(), it->second->getMembers().size(), it->second->getTopic()));
	}
	else {
		std::vector<std::string>	channel = split(msg.para[0], ',');
		for(size_t i = 0; i < channel.size(); i++) {
			Channel	*currentChannel = serv.getChannel(channel[i]);
			if (currentChannel)
				serv.sendTo(client, RPL_LIST(client.getNickname(), currentChannel->getName(), currentChannel->getMembers().size(), currentChannel->getTopic()));
		}
	}
	serv.sendTo(client, RPL_LISTEND(client.getNickname()));
}
