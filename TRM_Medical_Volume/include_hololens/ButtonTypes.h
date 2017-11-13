#pragma once

#include "Button.h"

class ButtonHandler
{
public:
	virtual void Button_Move_Action(long long currenttime) = 0;
	virtual void Button_Windowing_Action(long long currenttime) = 0;
	virtual void Button_Scaling_Action(long long currenttime) = 0;
};

class MoveButton :public Button
{
public:
	MoveButton(ButtonHandler* ui){
		this->user_interface = ui;
	};
	~MoveButton() {};
	void Action(long long currenttime) {
		TRM_utils::debug("MoveButton action!");
		user_interface->Button_Move_Action(currenttime);
	};
private:
	ButtonHandler* user_interface;
};

class ScalingButton :public Button
{
public:
	ScalingButton(ButtonHandler* ui) {
		this->user_interface = ui;
	};
	~ScalingButton() {};
	void Action(long long currenttime) {
		TRM_utils::debug("ScalingButton action!");
		user_interface->Button_Scaling_Action(currenttime);
	};
private:
	ButtonHandler* user_interface;
};

class WindowingButton :public Button
{
public:
	WindowingButton(ButtonHandler* ui) {
		this->user_interface = ui;
	};
	~WindowingButton() {};
	void Action(long long currenttime) {
		TRM_utils::debug("WindowingButton action!");
		user_interface->Button_Windowing_Action(currenttime);
	};
private:
	ButtonHandler* user_interface;
};