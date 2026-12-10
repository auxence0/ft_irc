# include "../inc/Client.hpp"
# include "../inc/Replies.hpp"

Client::Client(int fd, const std::string& address): fd_(fd), address_(address) {
	hasPass_ = false;
	toDisconnect_ = false;
	isRegistered_ = false;
	capNegotiate_ = false;
}
Client::Client(Client const &obj): fd_(obj.fd_), nickName_(obj.nickName_), userName_(obj.userName_), realName_(obj.realName_), address_(obj.address_), hasPass_(obj.hasPass_), entryBuffer_(obj.entryBuffer_), exitBuffer_(obj.exitBuffer_), toDisconnect_(obj.toDisconnect_),quitMsg_(obj.quitMsg_), isRegistered_(obj.isRegistered_),  capNegotiate_(obj.capNegotiate_){}

Client::~Client() {}

int	Client::getFD() const{
	return fd_;
}

const std::string&	Client::getEntryBuffer() {
	return entryBuffer_;
}

const std::string&	Client::getExitBuffer() {
	return exitBuffer_;
}

const std::string&	Client::getAddress() const {
	return address_;
}

const std::string&	Client::getUsername() const {
	return userName_;
}

const std::string	Client::getPrefix() const {
	return nickName_ + "!" + userName_ + "@" + address_;
}

const std::string&	Client::getQuitMsg() const {
	return quitMsg_;
}

bool	Client::hasPass() const {
	return hasPass_;
}

bool	Client::isRegistered() const {
	return isRegistered_;
}

bool	Client::isToDisconnect() const {
	return toDisconnect_;
}

void	Client::setPass(bool status) {
	hasPass_ = status;
}

void	Client::setNickname(const std::string& nickname) {
	nickName_ = nickname;
}

void	Client::setUsername(const std::string& username) {
	userName_ = username;
}

void	Client::setRealname(const std::string& realname) {
	realName_ = realname;
}

void	Client::setToDisconnect(bool status) {
	toDisconnect_ = status;
}

void	Client::setQuitMsg(const std::string& msg) {
	quitMsg_ = msg;
}

void	Client::setCapNegotiate(bool status) {
	capNegotiate_ = status;
}

const std::string&	Client::getRealname() const {
	return realName_;
}

const std::string&	Client::getNickname() const {
	return nickName_;
}

void	Client::enqueue(const std::string& line) {
	exitBuffer_.append(line + "\r\n");
}

void	Client::checkRegistered() {
	if (!isRegistered_ && !capNegotiate_ && !nickName_.empty() && hasPass_ && !userName_.empty() && !realName_.empty()) {
		isRegistered_ = true;
		enqueue(RPL_WELCOME(nickName_, nickName_ + "[!" + userName_ + "@" + address_ + "]"));
	}
}
