#pragma once

#ifndef _GRAPHICSMANAGER_H_
#define _GRAPHICSMANAGER_H_

#include "d3dclass.h"
#include "cameraclass.h"
#include "Medical_Volume.h"

const bool FULL_SCREEN = false;
const bool VSYNC_ENABLED = true;
const float SCREEN_DEPTH = 10000.0f;
const float SCREEN_NEAR = 0.1f;

class graphics_manager
{
public:
	graphics_manager();
	graphics_manager(const graphics_manager&);
	~graphics_manager();

	bool Initialize(int, int, HWND);
	void Shutdown();
	
	//This is run constantly in a loop by core that only checks for user input and runs this function
	//All it does is run Render()
	bool Frame();

private:
	float z_value = 0;
	float pitch = 0;
	float yaw = 0;
	float roll = 0;

	int lastmillis = 0;
	
	bool Render(); //This is the central graphics loop
	D3DClass* m_Direct3D;
	CameraClass* m_Camera;
	Medical_Volume* m_medvol;
};

#endif