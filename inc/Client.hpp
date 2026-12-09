#pragma once

#include <string>
 class Client
 {
	public:
		Client(int fd, const std::string& address);
		Client(Client const &obj);
		~Client();

		int					getFD() const;
		bool				isRegistered() const;
		bool				hasPass() const;
		bool				isToDisconnect() const;
		const std::string&	getNickname() const;
		const std::string&	getUsername() const;
		const std::string&	getRealname() const;
		const std::string&	getAddress() const;
		const std::string&	getPrefix() const;
		
		void				setNickname(const std::string& nickname);
		void				setUsername(const std::string& username);
		void				setRealname(const std::string& realname);
		void				setQuitMsg(const std::string& msg);
		void				setPass(bool status);
		void				setCapNegotiate(bool status);
		void				setToDisconnect(bool status);
		void				enqueue(const std::string& line);
		void				requestDisconnect(const std::string& quitMsg);
		void				checkRegistered();
		void				disconnectClient();

		std::string&		getEntryBuffer();
		std::string&		getExitBuffer();
		const std::string&	getQuitMsg() const;

	private:
		int			fd_;
		std::string	nickName_;
		std::string	userName_;
		std::string	realName_;
		std::string	address_;
		std::string	entryBuffer_;
		std::string	exitBuffer_;
		std::string	quitMsg_;
		bool		isRegistered_;
		bool		toDisconnect_;
		bool		hasPass_;
		bool		capNegotiate_;

		Client();
		Client	&operator=(Client const &rhs);
};