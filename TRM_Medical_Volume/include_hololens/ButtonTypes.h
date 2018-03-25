#pragma once

#include "Button.h"



class MoveButtonHandler
{
public:
	virtual void Button_Move_Action(long long currenttime) = 0;
};

class MoveButton :public Button
{
public:
	MoveButton(MoveButtonHandler* ui){
		this->user_interface = ui;
	};
	~MoveButton() {};
	void Action(long long currenttime) {
		TRM_utils::debug("MoveButton action!");
		user_interface->Button_Move_Action(currenttime);
	};
private:
	MoveButtonHandler* user_interface;
};

class ScalingButtonHandler
{
public:
	virtual void Button_Scaling_Action(long long currenttime) = 0;
};

class ScalingButton :public Button
{
public:
	ScalingButton(ScalingButtonHandler* ui) {
		this->user_interface = ui;
	};
	~ScalingButton() {};
	void Action(long long currenttime) {
		TRM_utils::debug("ScalingButton action!");
		user_interface->Button_Scaling_Action(currenttime);
	};
private:
	ScalingButtonHandler* user_interface;
};

class WindowingButtonHandler
{
public:
	virtual void Button_Windowing_Action(long long currenttime) = 0;
};

class WindowingButton :public Button
{
public:
	WindowingButton(WindowingButtonHandler* ui) {
		this->user_interface = ui;
	};
	~WindowingButton() {};
	void Action(long long currenttime) {
		TRM_utils::debug("WindowingButton action!");
		user_interface->Button_Windowing_Action(currenttime);
	};
private:
	WindowingButtonHandler* user_interface;
};

class MedicalVolumeButtonHandler :
	public MoveButtonHandler,
	public ScalingButtonHandler,
	public WindowingButtonHandler
{
};