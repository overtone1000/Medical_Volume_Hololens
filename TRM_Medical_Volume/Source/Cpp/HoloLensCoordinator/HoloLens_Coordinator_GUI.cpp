#include "HoloLens_Coordinator_GUI.h"

HoloLens_Coordinator_GUI::HoloLens_Coordinator_GUI()
{
}

HoloLens_Coordinator_GUI::~HoloLens_Coordinator_GUI()
{
}

bool HoloLens_Coordinator_GUI::Initialize(HWND application_main_window)
{

	this->main_window = application_main_window;

	//TRM::Win32Common::ShowTaskDialog(L"Medical Holographics Desktop", L"Loading state.");
	this->LoadState();

	//TRM::Win32Common::ShowTaskDialog(L"Medical Holographics Desktop", L"Creating font.");
	LOGFONTW font_params;
	ZeroMemory(&font_params, sizeof(font_params));
	font_params.lfHeight = font_height;
	lstrcpyW(font_params.lfFaceName, L"Segoe UI");
	//strcpyW(L"Segoe UI", font_params.lfFaceName);
	default_font = CreateFontIndirect(&font_params);

	if (!default_font)
	{
		TRM::Output::debug("Font creation failed.");
	}

	//TRM::Win32Common::ShowTaskDialog(L"Medical Holographics Desktop", L"Creating menus.");
	HMENU top = GetMenu(application_main_window);

	//Clear the menu
	int menu_item_count = GetMenuItemCount(top);
	for (int n = 0; n < menu_item_count; n++)
	{
		DeleteMenu(top, 0, MF_BYPOSITION);
	}

	//AddChild menu bar items
	video = CreateMenu();
	AppendMenuW(top, MF_POPUP, (UINT_PTR)video, L"Video");
	AppendMenuW(video, MF_POPUP, (UINT_PTR)mi_device_parent.menu, L"Device");
	AppendMenuW(video, MF_POPUP, (UINT_PTR)mi_stream_parent.menu, L"Stream");
	AppendMenuW(video, MF_SEPARATOR, NULL, NULL);
	AppendMenuW(video, MF_UNCHECKED, PAUSE_STREAM, L"Pause");
	AppendMenuW(video, MF_SEPARATOR, NULL, NULL);
	AppendMenuW(video, MF_UNCHECKED, SAVE_TO_FILE, L"Save to File");
	AppendMenuW(video, MF_UNCHECKED, LOAD_FROM_FILE, L"Load from File");

	interaction = CreateMenu();
	AppendMenuW(top, MF_POPUP, (UINT_PTR)interaction, L"Interaction");
	AppendMenuW(interaction, MF_UNCHECKED, PLACE_ROI, L"Region of Interest");
	AppendMenuW(interaction, MF_UNCHECKED, CHANGE_THRESHOLD, L"Change Thresohold");

	manipulation = CreateMenu();
	AppendMenuW(top, MF_POPUP, (UINT_PTR)manipulation, L"Manipulation");//
	AppendMenuW(manipulation, MF_UNCHECKED, ENABLE_MANIPULATION, L"Enabled");

	INITCOMMONCONTROLSEX  ccinit;
	ccinit.dwICC = ICC_INTERNET_CLASSES | ICC_LISTVIEW_CLASSES;
	ccinit.dwSize = sizeof(INITCOMMONCONTROLSEX);
	if (!InitCommonControlsEx(&ccinit)) //LockEngine the IP control
	{
		TRM::Output::debug("Coulnd't initialize internet commmon controls.");
	}

	SendMessage(main_window, WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));

	WindowObject::WindowObject_Params wo_params;
	Control::Control_Params c_params;
	c_params.parent_handle = main_window;

	//TRM::Win32Common::ShowTaskDialog(L"Medical Holographics Desktop", L"Updating device list.");
	UpdateDeviceList();

	/*
	//Device combobox label
	{
		wo_params.left = column_1_left;
		wo_params.top = window_margin;
		wo_params.width = column_1_width;
		wo_params.height = font_plus_margin;
	}
	device_cb_label.text = L"Video device:";
	device_cb_label.SetParameters(wo_params);

	//Device combobox
	{
		c_params.class_name = WC_COMBOBOX;
		c_params.window_name = L"";
		c_params.style = CBS_DROPDOWN | CBS_HASSTRINGS | WS_CHILD | WS_OVERLAPPED | WS_VISIBLE | WS_VSCROLL;
		wo_params.left = column_1_left;
		wo_params.top = device_cb_label.Bottom() + window_margin;
		wo_params.width = column_1_width;
		wo_params.height = font_plus_margin * 4;

		if (!device_cb.Create((HINSTANCE)GetWindowLong(main_window, GWL_HINSTANCE), this, c_params, wo_params))
		{
			return false;
		}
		SendMessage(device_cb.Handle(), WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));
	}
	*/

	

	/*
	//Stream listview label
	{
		wo_params.left = column_1_left;
		wo_params.top = device_cb.Top() + font_plus_margin + window_margin;
		wo_params.width = column_1_width;
		wo_params.height = font_plus_margin;
	}
	stream_lv_label.text = L"Video format:";
	stream_lv_label.SetParameters(wo_params);

	//Stream listview
	{
		c_params.class_name = WC_LISTVIEW;
		c_params.window_name = L"";
		c_params.style = WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_EDITLABELS;
		//c_params.menu_arg = (HMENU)IDM_CODE_SAMPLES;
		wo_params.left = column_1_left;
		wo_params.top = stream_lv_label.Bottom() + window_margin;
		wo_params.width = column_1_width;
		wo_params.height = font_plus_margin * 6;

		if (!stream_lv.Create((HINSTANCE)GetWindowLong(main_window, GWL_HINSTANCE), this, c_params, wo_params))
		{
			return false;
		}

		SendMessage(stream_lv.Handle(), WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));

		//Create the columns
		LVCOLUMN lvc;
		// Initialize the LVCOLUMN structure.
		// The mask specifies that the format, width, text,
		// and subitem members of the structure are valid.
		lvc.mask = LVCF_FMT | LVCF_WIDTH | LVCF_TEXT | LVCF_SUBITEM;

		// AddChild the columns.
		std::vector<std::wstring> columns;
		columns.push_back(L"Resolution");
		columns.push_back(L"Format");
		columns.push_back(L"Framerate");
		int iCol = 0;
		for (auto it = columns.begin();it!=columns.end();it++)
		{
			lvc.iSubItem = iCol++;
			lvc.pszText = (WCHAR*)(it->data());
			lvc.cx = 20;               // Width of column in pixels.

			lvc.fmt = LVCFMT_LEFT;  // Left-aligned column.
										// Load the names of the column headings from the string resources.
			// Insert the columns into the list view.
			if (ListView_InsertColumn(stream_lv.Handle(), iCol, &lvc) == -1)
				return FALSE;
		}

		LVITEM lvI;

		// Initialize LVITEM members that are common to all items.
		lvI.pszText = LPSTR_TEXTCALLBACK; // Sends an LVN_GETDISPINFO message.
		lvI.mask = LVIF_TEXT | LVIF_IMAGE | LVIF_STATE;
		lvI.stateMask = 0;
		lvI.iSubItem = 0;
		lvI.state = 0;

		// Initialize LVITEM members that are different for each item.
		for (int index = 0; index < 3; index++)
		{
			lvI.iItem = index;
			lvI.iImage = index;

			// Insert items into the list.
			if (ListView_InsertItem(stream_lv.Handle(), &lvI) == -1)
				return FALSE;
		}
	}
	*/

	//TRM::Win32Common::ShowTaskDialog(L"Medical Holographics Desktop", L"Creating compression combobox.");
	//Compression combobox label
	{
		wo_params.left = column_1_left;
		wo_params.top = window_margin;
		wo_params.width = column_1_width;
		wo_params.height = font_plus_margin;
	}
	comp_label.text = L"Compression format:";
	comp_label.SetParameters(wo_params);

	//Compression combobox
	{
		c_params.class_name = WC_COMBOBOX;
		c_params.window_name = L"";
		c_params.style = CBS_DROPDOWN | CBS_HASSTRINGS | WS_CHILD | WS_OVERLAPPED | WS_VISIBLE | WS_VSCROLL;
		wo_params.left = column_1_left;
		wo_params.top = comp_label.Bottom() + window_margin;
		wo_params.width = column_1_width;
		wo_params.height = font_plus_margin * 4;
		
		if (!comp_cb.Create((HINSTANCE)GetWindowLongPtr(main_window, GWLP_HINSTANCE), (HMENU)COMPRESSION_COMBOBOX, c_params, wo_params))
		{
			return false;
		}
		SendMessage(comp_cb.Handle(), WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));

		std::vector<MF_Grabber::ImageStream_OutputFormat> formats;
		formats.push_back(MF_Grabber::ImageStream_OutputFormat::NV12);
		formats.push_back(MF_Grabber::ImageStream_OutputFormat::H264);
		formats.push_back(MF_Grabber::ImageStream_OutputFormat::MJPG);
		for (auto it = formats.begin(); it!= formats.end(); it++)
		{
			SendMessage(comp_cb.Handle(), CB_ADDSTRING, 0, (LPARAM)(MF_Grabber::CompressionFormat(*it)).c_str());
		}

		// Send the CB_SETCURSEL message to display an initial item 
		//  in the selection field  
		user_selected_output_format = MF_Grabber::ImageStream_OutputFormat::MJPG;
		SendMessage(comp_cb.Handle(), CB_SETCURSEL, (WPARAM)user_selected_output_format, (LPARAM)0);
	}

	//TRM::Win32Common::ShowTaskDialog(L"Medical Holographics Desktop", L"Creating IP box.");
	//IP box
	{
		c_params.class_name = WC_IPADDRESS;
		c_params.window_name = L"";
		c_params.style = WS_CHILD | WS_VISIBLE;
		wo_params.left = column_1_left;
		wo_params.top = comp_cb.Top() + font_plus_margin + window_margin;
		wo_params.width = IP_cont_width;
		wo_params.height = font_plus_margin;
		
		if (!IP_box.Create((HINSTANCE)GetWindowLongPtr(main_window, GWLP_HINSTANCE), (HMENU)IP_CONTROL, c_params, wo_params))
		{
			return false;
		}
		SendMessage(IP_box.Handle(), WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));
		LPARAM ip_initial MAKEIPADDRESS(
			state.IP_address[0],
			state.IP_address[1],
			state.IP_address[2],
			state.IP_address[3]);
		SendMessage(IP_box.Handle(), IPM_SETADDRESS, 0, ip_initial);
	}

	//TRM::Win32Common::ShowTaskDialog(L"Medical Holographics Desktop", L"Creating connect button.");
	//Connect button
	{
		c_params.class_name = L"BUTTON";
		c_params.window_name = L"Connect";
		c_params.style = WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON;
		wo_params.left = column_1_left;
		wo_params.top = IP_box.Bottom() + window_margin;
		wo_params.width = column_1_width;
		wo_params.height = font_plus_margin;
		
		if (!connect_button.Create((HINSTANCE)GetWindowLongPtr(main_window, GWLP_HINSTANCE), HMENU(CONNECT_BUTTON_ID), c_params, wo_params))
		{
			return false;
		}
		SendMessage(connect_button.Handle(), WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));
	}

	//TRM::Win32Common::ShowTaskDialog(L"Medical Holographics Desktop", L"Creating image window.");
	//Image window (creates its own control)
	{
		wo_params.left = column_2_left;
		wo_params.top = window_margin;
		wo_params.width = 120;
		wo_params.height = 20;
		if (!scene_raw.Initialize(main_window, (HMENU)IMAGE_SCENE, wo_params))
		{
			TRM::Output::debug("Couldn't initialize image scene.");
			return false;
		}
		wo_params.top = wo_params.top + wo_params.height;
		if (!scene_manipulated.Initialize(main_window, (HMENU)IMAGE_SCENE, wo_params))
		{
			TRM::Output::debug("Couldn't initialize image scene.");
			return false;
		}
	}

	//Blob detector initialization
	cv::SimpleBlobDetector::Params detector_params;
	detector_params.filterByColor = true;
	detector_params.blobColor = 255;
	detector_params.minDistBetweenBlobs = 1;
	detector_params.filterByArea = true;
	detector_params.minArea = 5 * 5;
	detector_params.maxArea = 100 * 100;
	detector_params.filterByCircularity = false;
	detector_params.filterByConvexity = false;
	detector_params.filterByInertia = false;

	detector = cv::SimpleBlobDetector::create(detector_params);

	return true;
}

LRESULT HoloLens_Coordinator_GUI::HandleWM(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message)
	{
	case WM_COMMAND:
	{
		int wmId = LOWORD(wParam);
		switch (wmId)
		{
		case CONNECT_BUTTON_ID:
			StartImageStream();
			break;
		case COMPRESSION_COMBOBOX:
			if (HIWORD(wParam) == CBN_SELCHANGE)
			{
				user_selected_output_format = (MF_Grabber::ImageStream_OutputFormat)SendMessage(comp_cb.Handle(), CB_GETCURSEL, (WPARAM)0, (LPARAM)0);
				TRM::Output::debug("Compression control clicked, output type now " + TRM::Strings::tostring(user_selected_output_format));
			}
			break;
		break;
		case PAUSE_STREAM:
		{
			stream_paused = !stream_paused;

			MENUITEMINFOW info;
			ZeroMemory(&info, sizeof(info));
			info.cbSize = sizeof(MENUITEMINFOW);
			info.fMask = MIIM_STATE;

			if (stream_paused)
			{
				TRM::Output::debug("Pausing stream.");
				info.fState = MFS_CHECKED;
				mfg.Pause_Acquisition();
			}
			else
			{
				TRM::Output::debug("Resuming stream.");
				info.fState = MFS_UNCHECKED;
				mfg.Resume_Acquisition();
			}

			bool result=SetMenuItemInfoW(video, PAUSE_STREAM, false, &info);
			if (!result)
			{
				TRM::Output::debug(TRM::Strings::tohex(GetLastError()));
			}
			break;
		}
		case SAVE_TO_FILE:
		{
			std::string filename;
			const COMDLG_FILTERSPEC c_rgSaveTypes[] =
			{
				{ L"tiff (*.tiff)",       L"*.tiff" }
				//,
				//{ L"Web Page (*.htm; *.html)",    L"*.htm;*.html" },
			};
			LPCWSTR default_type = L"tiff";
			HRESULT hr = TRM::Win32Common::SaveAsDialog(&filename,c_rgSaveTypes,ARRAYSIZE(c_rgSaveTypes),default_type);
			if (hr!=S_OK || scene_raw.GetMat()->size().empty())
			{
				TRM::Output::debug("No image to save.");
				break;
			}

			std::vector<int> params;
			cv::Mat converted_for_saving;
			cv::cvtColor(*(scene_raw.GetMat()), converted_for_saving, CV_8U, 3);
			bool result = cv::imwrite(filename, converted_for_saving, params);
			break;
		}
		case LOAD_FROM_FILE:
		{
			std::string filename;
			const COMDLG_FILTERSPEC c_rgSaveTypes[] =
			{
				{ L"tiff (*.tiff)",       L"*.tiff" }
				//,
				//{ L"Web Page (*.htm; *.html)",    L"*.htm;*.html" },
			};
			LPCWSTR default_type = L"tiff";
			HRESULT hr = TRM::Win32Common::LoadDialog(&filename, c_rgSaveTypes, ARRAYSIZE(c_rgSaveTypes), default_type);
			if (hr != S_OK)
			{
				break;
			}
			cv::Mat from_file = cv::imread(filename, CV_LOAD_IMAGE_COLOR);
			cv::cvtColor(from_file, *(scene_raw.GetMat()), CV_8U, 4);

			scene_raw.ResizeTexture(from_file.cols, from_file.rows, DXGI_FORMAT_B8G8R8A8_UNORM);
			scene_manipulated.ResizeTexture(from_file.cols, from_file.rows, DXGI_FORMAT_B8G8R8A8_UNORM);

			scene_raw.LockEngine();
			scene_raw.UpdateTexture();
			scene_raw.RenderFrame();
			scene_raw.UnlockEngine();

			image_for_manipulation = scene_raw.GetMat()->clone();

			StartManipulation();
			image_available_for_manipulation = true;
			
			break;
		}
		case PLACE_ROI:
		{
			scene_raw.PlaceCircularROI();
			break;
		}
		case CHANGE_THRESHOLD:
		{
			scene_manipulated.SendMessagesToHandler(this);
			break;
		}
		case ENABLE_MANIPULATION:
		{
			manipulation_enabled = !manipulation_enabled;

			MENUITEMINFOW info;
			ZeroMemory(&info, sizeof(info));
			info.cbSize = sizeof(MENUITEMINFOW);
			info.fMask = MIIM_STATE;

			if (manipulation_enabled)
			{
				TRM::Output::debug("Stopping image manipulation.");
				info.fState = MFS_CHECKED;
				StartManipulation();
			}
			else
			{
				TRM::Output::debug("Starting image manipulation.");
				info.fState = MFS_UNCHECKED;
				StopManipulation();
			}

			bool result = SetMenuItemInfoW(manipulation, ENABLE_MANIPULATION, false, &info);
			if (!result)
			{
				TRM::Output::debug(TRM::Strings::tohex(GetLastError()));
			}
			break;
		}
		default:
			if (mi_device_parent.Contains_wmId(wmId))
			{
				unsigned int index = mi_device_parent.IndexOf_wmId(wmId);

				mi_device_parent.ClearChecks();
				mi_device_parent.SetCheck(index);

				if (!this->mfg.InitializeDevice(index))
				{
					TRM::Output::debug("Device initialization failed.");
					return 0;
				}
				if (!this->UpdateStreamList())
				{
					TRM::Output::debug("Stream list update failed.");
					return 0;
				}
			}
			else if (mi_stream_parent.Contains_wmId(wmId))
			{
				unsigned int index = mi_stream_parent.IndexOf_wmId(wmId);

				mi_stream_parent.ClearChecks();
				mi_stream_parent.SetCheck(index);

				mfg.SetScaleRatio(1.0f);

				if (!mfg.InitializeStream(index)) //This needs to be called after ScaleRatio
				{
					return 0;
				}

				StartImageAcquisition();
			}
			break;
		}
	}
	break;
	case WM_LBUTTONDOWN:
	{
		TRM::Output::debug("Unprocessed mouse input.");
	}
	break;
	case WM_PAINT:
	{
		Repaint();
	}
	break;
	case WM_SIZE:
	{
		int width = LOWORD(lParam);
		int height = HIWORD(lParam);

		Resize(width, height);
	}
	break;
	case WM_DESTROY: //vs WM_CLOSE or WM_DESTROY?
	{
		PostQuitMessage(0);
		Destroy();
	}
		break;
	default:
		return DefWindowProc(hWnd, message, wParam, lParam);
	}
	
	return 0;
}

LRESULT HoloLens_Coordinator_GUI::ProcessChildMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg)
	{
	case WM_LBUTTONDOWN:
	{
		drag_initialized = true;
		last_mouse_drag_pos[0] = GET_X_LPARAM(lParam);
		last_mouse_drag_pos[1] = GET_Y_LPARAM(lParam);
		break;
	}
	case WM_LBUTTONUP:
	{
		drag_initialized = false;
		break;
	}
	case WM_MOUSEMOVE:
	{
		if (drag_initialized)
		{
			int this_mouse_drag_pos[2] = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
			int delta[2] =
			{
				this_mouse_drag_pos[0] - last_mouse_drag_pos[0],
				this_mouse_drag_pos[1] - last_mouse_drag_pos[1]
			};

			if (wParam & MK_LBUTTON)
			{
				coef += delta[0] * 0.05;
			}

			last_mouse_drag_pos[0] = this_mouse_drag_pos[0];
			last_mouse_drag_pos[1] = this_mouse_drag_pos[1];

			coef = std::max(coef, 0.0f);

			image_available_for_manipulation = true;
		}
		break;
	}
	}

	return DefSubclassProc(hWnd, msg, wParam, lParam);
}

void HoloLens_Coordinator_GUI::Update()
{
}

void HoloLens_Coordinator_GUI::Repaint()
{
	PAINTSTRUCT ps;
	HDC hdc = BeginPaint(main_window, &ps);

	device_cb_label.Repaint(default_font, hdc);
	stream_lv_label.Repaint(default_font, hdc);
	comp_label.Repaint(default_font, hdc);
	

	EndPaint(main_window, &ps);
}

void HoloLens_Coordinator_GUI::Resize(int width, int height)
{
	int static_width = width - column_2_left - window_margin;
	int static_height = height - window_margin * 2;
	
	scene_raw.Window_Resized(column_2_left, window_margin, static_width, static_height/2);
	scene_manipulated.Window_Resized(column_2_left, window_margin+ static_height / 2, static_width, static_height/2);
}

void HoloLens_Coordinator_GUI::Destroy()
{
	DeleteObject(default_font);
}

bool HoloLens_Coordinator_GUI::UpdateDeviceList()
{
	std::vector<std::wstring> devices;

	if (!mfg.FindDevices())
	{
		return false;
	}
	std::vector<std::string>* new_devices = mfg.GetDeviceList();
	devices.clear();

	for (auto it = new_devices->begin(); it != new_devices->end(); it++)
	{
		devices.push_back(TRM::Strings::towstring(*it));
	}

	mi_device_parent.SetMenuItems(devices, DEVICE_ID_START);
	
	UpdateStreamList(); //Have to do this here to avoid ID conflicts.

	return true;
}

bool HoloLens_Coordinator_GUI::UpdateStreamList()
{
	std::vector<std::wstring> streams;

	std::vector<MF_Grabber::Stream>* new_streams = mfg.GetStreamList();
	streams.clear();

	for (auto it = new_streams->begin(); it != new_streams->end(); it++)
	{
		streams.push_back(TRM::Strings::towstring(it->StringRepresentation()));
	}

	mi_stream_parent.SetMenuItems(streams, mi_device_parent.ChildCount() + DEVICE_ID_START);

	return true;
}

void HoloLens_Coordinator_GUI::AcquisitionLoop()
{
	TRM::Output::debug("Starting acquisition.");
	mfg.Start_Asynchronous_Acquisition(user_selected_output_format);

	scene_raw.ResizeTexture(mfg.GetImageWidth(), mfg.GetImageHeight(), mfg.Uncompressed_DXGI_Format);

	//image_data.resize(mfg.GetImageHeight()*mfg.GetImageWidth()*bytes_per_pixel);
	*(scene_raw.GetMat()) = cv::Mat(mfg.GetImageHeight(), mfg.GetImageWidth(), CV_8UC4, cv::Scalar(0, 0, 0, 255));
	image_for_manipulation = scene_raw.GetMat()->clone();
	image_available_for_manipulation = false;
	
	//StartManipulation();

	TRM::Output::debug("Starting acquisition loop.");
	
	
	while (continue_acquisition)
	{
	
		if (!(continue_stream && tcp_connection_good))//In this case, this loop should tell the image grabber when to acquire the next image
		{
			if (mfg.New_Asynchronous_Image_Available())
			{
				image_ready_for_display = true; //it should also tell itself an image is ready for display, which is handled below.
				std::vector<unsigned char>* raw_image = mfg.GetCurrentImageUncompressedBackbufferData();
				memcpy(scene_raw.GetMat()->data, raw_image->data(), raw_image->size());

				MF_Grabber::Image_For_Comm thisimage = mfg.GetCurrentImageDataAndAcquireNext();
			}
		}

		if (image_ready_for_display)
		{
			image_ready_for_display = false;

			if (!image_available_for_manipulation)
			{
				image_available_for_manipulation = true;
				image_for_manipulation = scene_raw.GetMat()->clone();
			}

			scene_raw.LockEngine();
			scene_raw.UpdateTexture();
			scene_raw.RenderFrame();
			scene_raw.UnlockEngine();
		}
	}

	continue_manipulation = false;
	image_available_for_manipulation = false;

	TRM::Output::debug("Exiting acquisition loop.");
	scene_manipulated.SetDefaultTextureResourceView();
}

void HoloLens_Coordinator_GUI::ManipulationLoop()
{
	TRM::Output::debug("Starting manipulation.");

	*(scene_manipulated.GetMat()) = scene_raw.GetMat()->clone();
	//scene_manipulated.ResizeTexture(mfg.GetImageWidth(), mfg.GetImageHeight(), mfg.Uncompressed_DXGI_Format);
	scene_manipulated.ResizeTexture(scene_raw.ImageWidth(), scene_raw.ImageHeight(), scene_raw.GetTextureFormat());

	TRM::Output::debug("Starting manipulation loop.");
	//int loopcount = 0;
	while (continue_manipulation)
	{
		//TRM::Output::debug("Continuing.");
		if (image_available_for_manipulation)
		{
			*(scene_manipulated.GetMat())=ManipulateImage();

			scene_manipulated.LockEngine();
			scene_manipulated.UpdateTexture();
			scene_manipulated.RenderFrame();
			scene_manipulated.UnlockEngine();
		}
		else
		{
			std::this_thread::yield();
		}
	}
	TRM::Output::debug("Exiting manipulation loop.");
	scene_manipulated.SetDefaultTextureResourceView();
}

void HoloLens_Coordinator_GUI::StartImageAcquisition()
{
	continue_acquisition = false;
	if (image_thread.joinable())
	{
		image_thread.join();
	}
	
	continue_acquisition = true;
	image_thread = std::thread(&HoloLens_Coordinator_GUI::AcquisitionLoop, this);
}

void HoloLens_Coordinator_GUI::StartManipulation()
{
	continue_manipulation = false;
	if (manipulation_thread.joinable())
	{
		manipulation_thread.join();
	}

	continue_manipulation = true;
	manipulation_thread = std::thread(&HoloLens_Coordinator_GUI::ManipulationLoop, this);
}

void HoloLens_Coordinator_GUI::StopManipulation()
{
	continue_manipulation = false;
}

void HoloLens_Coordinator_GUI::StartImageStream()
{
	DWORD CurAddress;

	LRESULT SM = SendMessage(IP_box.Handle(), IPM_GETADDRESS, 0,
		(LPARAM)(LPDWORD)&CurAddress);

	state.IP_address[0] = FIRST_IPADDRESS((LPARAM)CurAddress);
	state.IP_address[1] = SECOND_IPADDRESS((LPARAM)CurAddress);
	state.IP_address[2] = THIRD_IPADDRESS((LPARAM)CurAddress);
	state.IP_address[3] = FOURTH_IPADDRESS((LPARAM)CurAddress);

	SaveState();

	std::string IP_as_string =
		TRM::Strings::tostring(state.IP_address[0]) + '.' +
		TRM::Strings::tostring(state.IP_address[1]) + '.' +
		TRM::Strings::tostring(state.IP_address[2]) + '.' +
		TRM::Strings::tostring(state.IP_address[3]);

	continue_stream = false;
	if (stream_thread.joinable())
	{
		stream_thread.join();
	}

	continue_stream = true;
	//StreamImage_Loop
	stream_thread = std::thread(&HoloLens_Coordinator_GUI::StreamLoop2, this, IP_as_string); //TODO Can't just use this function as is. They both pull images from mfg using GetCurrentImageDataAndAcquireNext. Need to modify the existing function.
}

void HoloLens_Coordinator_GUI::StopImageStream()
{
	continue_stream = false;
}


void HoloLens_Coordinator_GUI::SaveState()
{
	std::ofstream file;

	//Delete the file if it exists
	if (TRM::FileSystem::fileexists(statefile.c_str()))
	{
		std::remove(statefile.c_str());
	}

	//Open in binary mode (no character type processing such as newline)
	file.open(statefile, std::ios::binary);

	file.write((char*)&state, sizeof(state));

	//Close when finished
	file.close();
}

void HoloLens_Coordinator_GUI::LoadState()
{
	std::ifstream file;

	//Delete the file if it exists
	if (TRM::FileSystem::fileexists(statefile.c_str()))
	{
		//Open in binary mode (no character type processing such as newline)
		file.open(statefile, std::ios::binary);

		file.read((char*)&state, sizeof(state));

		//Close when finished
		file.close();
	}
}

void HoloLens_Coordinator_GUI::StreamLoop2(std::string IP_address)
{
	//int current_n = 0;
	//int current_color = 0;

	//bool continue_loop = true;
	bool initialize_TCP = true;
	//bool image_grab_successful;

	//int target_millis_between_frames = 1000 / mfg.GetMaxFrameRate();
	//if (target_millis_between_frames > 100)
	//{
	//	target_millis_between_frames = 100;
	//}
	//TRM::Time::stopwatch sw_total;
	//sw_total.start();

	//TRM::Time::stopwatch sw_image_grab;
	//TRM::Time::stopwatch sw_tcp;
	//TRM::Time::stopwatch sw_idle;

	//int this_millis_between_frames;

	TCP::CommandHeader ch;

	//TRM::Time::stopwatch sw_message;
	//sw_message.start();
	//int message_millis = 5000;
	//int framecount = 0;

	//Fix IP address in case it came across as a URL
	if (IP_address.substr(0, 7) == "http://")
	{
		IP_address = IP_address.substr(7, IP_address.length() - 7);
	}
	if (IP_address.substr(IP_address.length() - 1, 1) == "/")
	{
		IP_address = IP_address.substr(0, IP_address.length() - 1);
	}

	//int bytes_per_frame=0;

	while (continue_stream)
	{
		if (initialize_TCP)
		{
			tcp_client.CloseConnections();
			udp_client.CloseConnections();

			tcp_client.StartTCPClient(IP_address, ImageStream_TCPConstants::TCP_Port);

			ch.command = ImageStream_TCPConstants::Commands::handshake;
			ch.command_length = 0;
			bool initialization_success = false;
			initialization_success = tcp_client.SendToServer(ch, nullptr);

			if (initialization_success)
			{
				mfg.Start_Asynchronous_Acquisition(user_selected_output_format);

				ch.command = ImageStream_TCPConstants::Commands::set_image_parameters;
				std::vector<int> param_data(2);
				ch.command_length = sizeof(int)*param_data.size();
				param_data[0] = mfg.GetResizedImageWidth();
				param_data[1] = mfg.GetResizedImageHeight();
				tcp_client.SendToServer(ch, (char*)param_data.data());

				asynchronous_maintain(&tcp_client);
				udp_client.StartUDPSender(IP_address, ImageStream_TCPConstants::UDP_Port);

				switch (user_selected_output_format)
				{
				case MF_Grabber::ImageStream_OutputFormat::NV12:
					ch.command = ImageStream_TCPConstants::Commands::update_image_dataNV12;
					break;
				case MF_Grabber::ImageStream_OutputFormat::H264:
					ch.command = ImageStream_TCPConstants::Commands::update_image_dataH264;
					break;
				case MF_Grabber::ImageStream_OutputFormat::MJPG:
					ch.command = ImageStream_TCPConstants::Commands::update_image_dataMJPG;
					break;
				default:
					return;
					break;
				}

				initialize_TCP = false;
			}
		}

		else // if sw_total.elapsed() >= target_millis_between_frames) //Should NOT throttle framerate this way.
		{
			//sw_idle.stop();

			//Save elapsed and reset sw_total to start counting time against the next iteration
			//this_millis_between_frames = sw_total.elapsed();
			//sw_total.reset();

			if (mfg.New_Asynchronous_Image_Available())
			{
				std::vector<unsigned char>* raw_image = mfg.GetCurrentImageUncompressedBackbufferData();
				memcpy(scene_raw.GetMat()->data, raw_image->data(), raw_image->size());
				image_ready_for_display = true;

				MF_Grabber::Image_For_Comm thisimage = mfg.GetCurrentImageDataAndAcquireNext();

				ch.command_length = thisimage.length;

				//sw_image_grab.stop();

				//framecount++;

				//sw_tcp.start();
				
				if (!tcp_connection_good)
				{
					initialize_TCP = true;
				}
				else
				{
					udp_client.SendCommand(ch, (char*)(thisimage.imagedata->data()));
				}
				//sw_tcp.stop();

				//int messagetime = sw_message.elapsed();
				//if (messagetime > message_millis)
				//{
				//	//Console output was slowing down TCP comm, so moved to another thread.
				//	Async_TCP_Output(framecount, thisimage.length * 8, messagetime, sw_image_grab.elapsed(), sw_tcp.elapsed(), sw_idle.elapsed());

				//	sw_message.reset();
				//	sw_image_grab.reset();
				//	sw_tcp.reset();
				//	sw_idle.reset();
				//	framecount = 0;
				//}
			}
			else
			{
				//sw_image_grab.start();
			}
		}
	}
}


cv::Mat HoloLens_Coordinator_GUI::ManipulateImage()
{
	cv::Mat initial_image = image_for_manipulation.clone();
	image_available_for_manipulation = false;
	cv::Mat manipulated_image = initial_image.clone();

	try
	{
		//b8g8r8a8

		//Per-pixel manipulation is quite slow.
		/*
		for (int y = 0; y < manipulated_image.rows; y++) {
		for (int x = 0; x < manipulated_image.cols; x++) {
		manipulated_image.at<cv::Vec4b>(y, x)[0] = 0;
		manipulated_image.at<cv::Vec4b>(y, x)[1] = 0;
		}
		}

		if (!binary_mask.at<unsigned char>(y, x))
		{
		}
		*/

		cv::Mat binary_mask;

		cv::Scalar low_boundary = mean - std_dev*coef;
		cv::Scalar high_boundary = mean + std_dev*coef;
		low_boundary[3] = 0;
		high_boundary[3] = 255;

		cv::inRange(initial_image, 
			low_boundary,
			high_boundary,
			binary_mask);

		//Keypoint Detection. This will probably be used later once masking has been refined.
		/*
		std::vector<cv::KeyPoint> keypoints;
		detector->detect(binary_mask, keypoints);

		cv::drawKeypoints(binary_mask, keypoints, manipulated_image, cv::Scalar(0, 255, 0, 255), cv::DrawMatchesFlags::DRAW_RICH_KEYPOINTS);

		cv::cvtColor(manipulated_image, manipulated_image, CV_8U, 4);
		manipulated_image = initial_image + manipulated_image;
		*/

		manipulated_image = cv::Mat::zeros(manipulated_image.size(), manipulated_image.type());
		initial_image.copyTo(manipulated_image, binary_mask);

		//Convert the binary mask to grayscale for bitwise operations
		//cv::cvtColor(binary_mask, binary_mask, cv::COLOR_GRAY2BGRA);

		//Bitwise operations are MUCH faster than per-pixel operations. Per-pixel will likely need to be avoided.
		//cv::bitwise_and(manipulated_image, binary_mask, manipulated_image);
	}
	catch (cv::Exception & e)
	{
		TRM::Output::debug(e.msg); // output exception message
		manipulated_image = initial_image; //default to no manipulation
	}

	return manipulated_image;
}

