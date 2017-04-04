#pragma once

#ifndef _USERINPUTMANAGER_H_
#define _USERINPUTMANAGER_H_

class user_input_manager
{
public:
	user_input_manager();
	user_input_manager(const user_input_manager&);
	~user_input_manager();

	void Initialize();

	void KeyDown(unsigned int);
	void KeyUp(unsigned int);

	bool IsKeyDown(unsigned int);

private:
	bool m_keys[256];
};

#endif