#include "HoloLens_Coordinator_GUI.h"



bool HoloLens_Coordinator_GUI::Connect_Button::Handle_WM(UINT message, WPARAM wParam, LPARAM lParam)
{
	parent->StartImageStream();
	
	return true;
}

bool HoloLens_Coordinator_GUI::IP_Control::Handle_WM(UINT message, WPARAM wParam, LPARAM lParam)
{
	TRM::Output::debug("IP Control clicked.");
	return true;
}

bool HoloLens_Coordinator_GUI::Compression_Combobox::Handle_WM(UINT message, WPARAM wParam, LPARAM lParam)
{
	if (message == WM_COMMAND)
	{
		if (HIWORD(wParam) == CBN_SELCHANGE)
		{
			parent->user_selected_output_format = (MF_Grabber::ImageStream_OutputFormat)SendMessage(this->Handle(), CB_GETCURSEL, (WPARAM)0, (LPARAM)0);
			TRM::Output::debug("Compression control clicked, output type now " + TRM::Strings::tostring(parent->user_selected_output_format));
		}
	}
	return true;
}


HoloLens_Coordinator_GUI::HoloLens_Coordinator_GUI()
{
}

HoloLens_Coordinator_GUI::~HoloLens_Coordinator_GUI()
{
	if (texture)
	{
		texture->Release();
		texture = nullptr;
	}
	if (texture_resourceview)
	{
		texture_resourceview->Release();
		texture_resourceview = nullptr;
	}
}

bool HoloLens_Coordinator_GUI::Initialize(HWND application_main_window)
{
	this->main_window = application_main_window;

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

	HMENU top = GetMenu(application_main_window);

	//Clear the menu
	int menu_item_count = GetMenuItemCount(top);
	for (int n = 0; n < menu_item_count; n++)
	{
		DeleteMenu(top, 0, MF_BYPOSITION);
	}

	//Add menu bar items
	HMENU video = CreateMenu();

	AppendMenuW(top, MF_POPUP, (UINT_PTR)video, L"Video");

	this->AddMenuParent(&mi_device_parent);
	AppendMenuW(video, MF_POPUP, (UINT_PTR)mi_device_parent.menu, L"Device");

	this->AddMenuParent(&mi_stream_parent);
	AppendMenuW(video, MF_POPUP, (UINT_PTR)mi_stream_parent.menu, L"Stream");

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

		// Add the columns.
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
		
		if (!comp_cb.Create((HINSTANCE)GetWindowLongPtr(main_window, GWLP_HINSTANCE), this, c_params, wo_params))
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

	//IP box
	{
		c_params.class_name = WC_IPADDRESS;
		c_params.window_name = L"";
		c_params.style = WS_CHILD | WS_VISIBLE;
		wo_params.left = column_1_left;
		wo_params.top = comp_cb.Top() + font_plus_margin + window_margin;
		wo_params.width = IP_cont_width;
		wo_params.height = font_plus_margin;
		
		if (!IP_box.Create((HINSTANCE)GetWindowLongPtr(main_window, GWLP_HINSTANCE), this, c_params, wo_params))
		{
			return false;
		}
		SendMessage(IP_box.Handle(), WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));
		LPARAM ip_initial MAKEIPADDRESS(192, 168, 1, 30);
		SendMessage(IP_box.Handle(), IPM_SETADDRESS, 0, ip_initial);
	}

	//Connect button
	{
		c_params.class_name = L"BUTTON";
		c_params.window_name = L"Connect";
		c_params.style = WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON;
		wo_params.left = column_1_left;
		wo_params.top = IP_box.Bottom() + window_margin;
		wo_params.width = column_1_width;
		wo_params.height = font_plus_margin;
		
		if (!connect_button.Create((HINSTANCE)GetWindowLongPtr(main_window, GWLP_HINSTANCE), this, c_params, wo_params))
		{
			return false;
		}
		SendMessage(connect_button.Handle(), WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));
	}

	//Image window (creates its own control)
	{
		wo_params.left = column_2_left;
		wo_params.top = window_margin;
		wo_params.width = 120;
		wo_params.height = 20;
		if (!image_scene.Initialize(main_window,this,wo_params))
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

void HoloLens_Coordinator_GUI::Update()
{
	//TRM::Output::debug("Update called.");
	image_scene.Update();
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
	
	image_scene.Window_Resized(column_2_left,window_margin,static_width,static_height);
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

	
	/*
	LRESULT res;
	res = SendMessage(device_cb.Handle(), CB_RESETCONTENT, 0, 0);
	if (res < 0)
	{
		TRM::Output::debug("Couldn't empty combobox.");
		return false;
	}

	for (auto it = devices.begin(); it != devices.end(); it++)
	{
		SendMessage(device_cb.Handle(), CB_ADDSTRING, 0, (LPARAM)it->c_str());
	}

	// Send the CB_SETCURSEL message to display an initial item 
	//  in the selection field  
	SendMessage(device_cb.Handle(), CB_SETCURSEL, (WPARAM)0, (LPARAM)0);
	*/

	//Clear the menu
	mi_device_parent.ClearMenu();

	while (mi_device_parent.children.size()<devices.size())
	{
		MI_Device* new_dev = new MI_Device(this);
		new_dev->index = mi_device_parent.children.size();
		this->AddControl(new_dev);
		mi_device_parent.children.push_back(new_dev);
	}

	for (int n = 0; n<devices.size(); n++)
	{
		AppendMenuW(mi_device_parent.menu, NULL, mi_device_parent.children[n]->wm_id, devices[n].c_str());
	}
	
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

	mi_stream_parent.ClearMenu();

	while (mi_stream_parent.children.size()<streams.size())
	{
		MI_Stream* new_dev = new MI_Stream(this);
		new_dev->index = mi_stream_parent.children.size();
		this->AddControl(new_dev);
		mi_stream_parent.children.push_back(new_dev);
	}

	for (int n = 0; n<streams.size(); n++)
	{
		AppendMenuW(mi_stream_parent.menu, NULL, mi_stream_parent.children[n]->wm_id, streams[n].c_str());
	}

	return true;
}

void HoloLens_Coordinator_GUI::ImageLoop()
{
	TRM::Output::debug("Starting acquisition.");
	mfg.Start_Asynchronous_Acquisition(user_selected_output_format);

	TRM::Output::debug("Acquisition started.");
	D3D11_TEXTURE2D_DESC texture_description;
	texture_description.Width = mfg.GetImageWidth();
	texture_description.Height = mfg.GetImageHeight();
	texture_description.MipLevels = 1;
	texture_description.Format = MF_Grabber::Uncompressed_DXGI_Format;
	texture_description.Usage = D3D11_USAGE_DYNAMIC;
	texture_description.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	texture_description.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	texture_description.MiscFlags = 0; //was 0 in old program
	texture_description.ArraySize = 1;
	texture_description.SampleDesc.Count = 1;
	texture_description.SampleDesc.Quality = 0;

	D3D11_SHADER_RESOURCE_VIEW_DESC srv_description;
	srv_description.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
	srv_description.Texture3D.MostDetailedMip = 0;
	srv_description.Texture3D.MipLevels = -1;
	srv_description.Format = texture_description.Format;

	if (texture)
	{
		texture->Release();
		texture = nullptr;
	}

	if (texture_resourceview)
	{
		texture_resourceview->Release();
		texture_resourceview = nullptr;
	}

	int bytes_per_pixel = 4;

	/*
	TRM::Output::debug("Filling initial data.");
	D3D11_SUBRESOURCE_DATA init;
	
	for (int n = 0; n < 3; n++)
	{
		initial_data[n].resize(mfg.GetImageHeight()*mfg.GetImageWidth()*bytes_per_pixel);
		unsigned char val[4] = { 0,0,0,0 };
		val[3] = 255;
		val[n] = 255;
		for (auto it = initial_data[n].begin(); it != initial_data[n].end(); it+=4)
		{
			memcpy(&(*it), val, bytes_per_pixel);
		}
	}
	
	init.pSysMem = initial_data[0].data();
	init.SysMemPitch = mfg.GetImageWidth()*bytes_per_pixel;
	init.SysMemSlicePitch = mfg.GetImageHeight()*mfg.GetImageWidth()*bytes_per_pixel;

	*/

	TRM::Output::debug("Creating textures.");
	image_scene.LockEngine();
	HRESULT res = image_scene.GetDevice()->CreateTexture2D(&texture_description, nullptr, &texture);
	image_scene.UnlockEngine();
	if (res != S_OK)
	{
		TRM::Output::debug("Error: Problem with texture 2D creation");
		return;
	}

	if (texture != nullptr)
	{
		image_scene.LockEngine();
		HRESULT res = image_scene.GetDevice()->CreateShaderResourceView(texture, &srv_description, &texture_resourceview);
		image_scene.UnlockEngine();
		if (res != S_OK)
		{
			TRM::Output::debug("Error: Problem with texture 2D resource view creation");
			return;
		}
	}
	
	
	//image_data.resize(mfg.GetImageHeight()*mfg.GetImageWidth()*bytes_per_pixel);
	initial_image = cv::Mat(mfg.GetImageHeight(), mfg.GetImageWidth(),CV_8UC4, cv::Scalar(0,0,0,255));

	image_scene.SetTextureResourceview(&texture_resourceview, mfg.GetImageWidth(), mfg.GetImageHeight());
	image_scene.RenderFrame();

	TRM::Output::debug("Starting acquisition loop.");
	//int loopcount = 0;
	while (continue_acquisition)
	{
		//TRM::Output::debug("Continuing.");
		if (mfg.New_Asynchronous_Image_Available())
		{
			//TRM::Output::debug("Image available.");
			std::vector<unsigned char>* raw_image = mfg.GetCurrentImageUncompressedBackbufferData();
			
			//memcpy(image_data.data(), raw_image->data(), raw_image->size());

			memcpy(initial_image.data, raw_image->data(), raw_image->size());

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
				cv::inRange(initial_image, cv::Scalar(nonred_low, nonred_low, red_low, 0), cv::Scalar(nonred_high, nonred_high, red_high, 255), binary_mask);

				std::vector<cv::KeyPoint> keypoints;
				detector->detect(binary_mask,keypoints);

				cv::drawKeypoints(
					binary_mask,
					keypoints,
					manipulated_image,
					cv::Scalar(0, 255, 0, 255),
					cv::DrawMatchesFlags::DRAW_RICH_KEYPOINTS);

				cv::cvtColor(manipulated_image, manipulated_image, cv::COLOR_RGB2BGRA);
				
				manipulated_image = initial_image + manipulated_image;

				//Convert the binary mask to grayscale for bitwise operations
				//cv::cvtColor(binary_mask, binary_mask, cv::COLOR_GRAY2BGRA);
			
				//Bitwise operations are MUCH faster than per-pixel operations. Per-pixel will likely need to be avoided.
				//cv::bitwise_and(manipulated_image, binary_mask, manipulated_image);

				image_scene.LockEngine();
				UpdateTexture(image_scene.GetDeviceContext());
				image_scene.RenderFrame();
				image_scene.UnlockEngine();

				MF_Grabber::Image_For_Comm thisimage = mfg.GetCurrentImageDataAndAcquireNext();
				//TRM::Output::debug("Image acquired.");

			}
			catch (cv::Exception & e)
			{
				TRM::Output::debug(e.msg); // output exception message
			}
		}
		else
		{
			std::this_thread::yield();
		}
	}
	TRM::Output::debug("Exiting acquisition loop.");
	image_scene.SetDefaultTextureResourceView();
}

void HoloLens_Coordinator_GUI::StartImageAcquisition()
{
	continue_acquisition = false;
	if (image_thread.joinable())
	{
		image_thread.join();
	}
	
	continue_acquisition = true;
	image_thread = std::thread(&HoloLens_Coordinator_GUI::ImageLoop, this);
}

void HoloLens_Coordinator_GUI::StartImageStream()
{
	DWORD CurAddress;

	LRESULT SM = SendMessage(IP_box.Handle(), IPM_GETADDRESS, 0,
		(LPARAM)(LPDWORD)&CurAddress);

	int IPPart1 = FIRST_IPADDRESS((LPARAM)CurAddress);
	int IPPart2 = SECOND_IPADDRESS((LPARAM)CurAddress);
	int IPPart3 = THIRD_IPADDRESS((LPARAM)CurAddress);
	int IPPart4 = FOURTH_IPADDRESS((LPARAM)CurAddress);

	std::string IP_as_string =
		TRM::Strings::tostring(IPPart1) + '.' +
		TRM::Strings::tostring(IPPart2) + '.' +
		TRM::Strings::tostring(IPPart3) + '.' +
		TRM::Strings::tostring(IPPart4);
}

void HoloLens_Coordinator_GUI::UpdateTexture(ID3D11DeviceContext * context)
{
	D3D11_MAPPED_SUBRESOURCE mapped;
	mapped.RowPitch = mfg.GetImageWidth();
	mapped.DepthPitch = mfg.GetImageHeight()*mfg.GetImageWidth();

	//TRM::Output::debug("Updating textures.");
	context->Map(texture, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
	//memcpy(mapped.pData, image_data.data(), image_data.size());
	memcpy(mapped.pData, manipulated_image.data, manipulated_image.dataend-manipulated_image.datastart);
	context->Unmap(texture, 0);
}

bool HoloLens_Coordinator_GUI::Stream_ListView::Handle_WM(UINT message, WPARAM wParam, LPARAM lParam)
{
	NMLVDISPINFO* plvdi;

	switch (message)
	{
	case WM_NOTIFY:
	{
		switch (((LPNMHDR)lParam)->code)
		
		case LVN_GETDISPINFO:
		{
			plvdi = (NMLVDISPINFO*)lParam;
			TRM::Output::debug("Received listview notify.");
			switch (plvdi->item.iSubItem)
			{
			case 0:
				plvdi->item.pszText = rgPetInfo[plvdi->item.iItem].szKind;
				break;

			case 1:
				plvdi->item.pszText = rgPetInfo[plvdi->item.iItem].szBreed;
				break;

			case 2:
				plvdi->item.pszText = rgPetInfo[plvdi->item.iItem].szPrice;
				break;

			default:
				break;
			}
			break;
		}
		return true;
	}
	default:
		return false;
	}
	
	// NOTE: In addition to setting pszText to point to the item text, you could 
	// copy the item text into pszText using StringCchCopy. For example:
	//
	// StringCchCopy(plvdi->item.pszText, 
	//                         plvdi->item.cchTextMax, 
	//                         rgPetInfo[plvdi->item.iItem].szKind);
}


bool HoloLens_Coordinator_GUI::Device_Combobox::Handle_WM(UINT message, WPARAM wParam, LPARAM lParam)
{
	TRM::Output::debug("Combobox device control clicked.");
	return true;
}

bool HoloLens_Coordinator_GUI::MI_Device_Parent::Handle_WM(UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message)
	{
	case WM_COMMAND:
	{
		

		return true;
	}
	default:
		TRM::Output::debug("MI_Device message " + TRM::Strings::tohex(message));
		break;
	}
	return false;
}

bool HoloLens_Coordinator_GUI::MI_Device::Handle_WM(UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message)
	{
	case WM_NOTIFY:
	{
		break;
	}
	case WM_COMMAND:
	{
		parent->mi_device_parent.ClearChecks();
		parent->mi_device_parent.SetCheck(this->index);

		if (!this->parent->mfg.InitializeDevice(this->index))
		{
			TRM::Output::debug("Device initialization failed.");
			return false;
		}
		if (!this->parent->UpdateStreamList())
		{
			TRM::Output::debug("Stream list update failed.");
			return false;
		}
		break;
	}
	default:
		TRM::Output::debug("MI_Device clicked, message " + TRM::Strings::tostring(message));
		break;
	}
	return false;
}

bool HoloLens_Coordinator_GUI::MI_Stream_Parent::Handle_WM(UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message)
	{
	case WM_NOTIFY:
	{
		break;
	}
	case WM_COMMAND:
	{
		break;
	}
	default:
		TRM::Output::debug("MI_Device clicked, message " + TRM::Strings::tostring(message));
		break;
	}
	return false;
}

bool HoloLens_Coordinator_GUI::MI_Stream::Handle_WM(UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message)
	{
	case WM_NOTIFY:
	{
		break;
	}
	case WM_COMMAND:
	{
		parent->mi_stream_parent.ClearChecks();
		parent->mi_stream_parent.SetCheck(this->index);

		parent->mfg.SetScaleRatio(1.0f);

		if (!parent->mfg.InitializeStream(this->index)) //This needs to be called after ScaleRatio
		{
			return EXIT_FAILURE;
		}

		parent->StartImageAcquisition();

		break;
	}
	default:
		TRM::Output::debug("MI_Stream clicked, message " + TRM::Strings::tostring(message));
		break;
	}
	return false;
}
