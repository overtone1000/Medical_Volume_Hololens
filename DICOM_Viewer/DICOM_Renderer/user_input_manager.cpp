#include "user_input_manager.h"

user_input_manager::user_input_manager()
{
}


user_input_manager::user_input_manager(const user_input_manager& other)
{
}


user_input_manager::~user_input_manager()
{
}


void user_input_manager::Initialize()
{
	int i;


	// Initialize_Components all the keys to being released and not pressed.
	for (i = 0; i<256; i++)
	{
		m_keys[i] = false;
	}

	return;
}


void user_input_manager::KeyDown(unsigned int input)
{
	// If a key is pressed then save that state in the key array.
	m_keys[input] = true;
	return;
}


void user_input_manager::KeyUp(unsigned int input)
{
	// If a key is released then clear that state in the key array.
	m_keys[input] = false;
	return;
}


bool user_input_manager::IsKeyDown(unsigned int key)
{
	// Return what state the key is in (pressed/not pressed).
	return m_keys[key];
}
