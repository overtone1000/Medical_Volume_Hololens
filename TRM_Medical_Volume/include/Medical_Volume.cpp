#include "pch.h"
#include "Medical_Volume.h"

Medical_Volume::Medical_Volume() :
	mesh_slice(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST, D3D11_CULL_BACK),
	mesh_slicerim(D3D11_PRIMITIVE_TOPOLOGY_LINELIST, D3D11_CULL_BACK),
	mesh_cube(D3D11_PRIMITIVE_TOPOLOGY_LINELIST, D3D11_CULL_BACK),
	mesh_3Dcursor(D3D11_PRIMITIVE_TOPOLOGY_LINELIST, D3D11_CULL_BACK),
	mesh_axes(D3D11_PRIMITIVE_TOPOLOGY_LINELIST, D3D11_CULL_BACK),
	mesh_raycast(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST, D3D11_CULL_BACK)
{
	t_shader = new textureshader();
	c_shader = new colorshader();
}


Medical_Volume::~Medical_Volume()
{
	ReleaseResources();
	if (t_shader) { t_shader->Shutdown(); delete t_shader; }
	if (c_shader) { c_shader->Shutdown(); delete c_shader; }
	if (sampler) { delete sampler; }
	if (model) { delete model; }
}

Medical_Texture3D * Medical_Volume::GetTexture()
{
	return t3D;
}

ID3D11SamplerState * Medical_Volume::GetSamplerState()
{
	return sampler;
}

ID3D11SamplerState* Medical_Volume::CreateSamplerState(ID3D11Device* dev)
{
	D3D11_SAMPLER_DESC samplerDesc;
	samplerDesc.Filter = D3D11_FILTER::D3D11_FILTER_MIN_MAG_MIP_LINEAR;
	samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_MODE::D3D11_TEXTURE_ADDRESS_BORDER;
	samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_MODE::D3D11_TEXTURE_ADDRESS_BORDER;
	samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_MODE::D3D11_TEXTURE_ADDRESS_BORDER;
	samplerDesc.MipLODBias = 0.0f;
	samplerDesc.MaxAnisotropy = 1;
	samplerDesc.ComparisonFunc = D3D11_COMPARISON_ALWAYS;
	samplerDesc.BorderColor[0] = 0;
	samplerDesc.BorderColor[1] = 0;
	samplerDesc.BorderColor[2] = 0;
	samplerDesc.BorderColor[3] = 0;
	samplerDesc.MinLOD = 0;
	samplerDesc.MaxLOD = 0; //D3D11_FLOAT32_MAX;

	ID3D11SamplerState* retval;
	dev->CreateSamplerState(&samplerDesc, &retval);
	return retval;
}


void Medical_Volume::SetDisplayMode(DisplayMode new_mode)
{
	switch (mode)
	{
	case DisplayMode::Demonstration:
		break;
	case DisplayMode::OrientationSlice:
		TRM_utils::debug("Mode set to orientation slice.");
		break;
	case DisplayMode::LockedSlice:
		TRM_utils::debug("Mode set to locked slice.");
		break;
	case DisplayMode::FloatingSlice:
		TRM_utils::debug("Mode set to floating slice.");
		break;
	}
	this->mode = new_mode;
}



void Medical_Volume::Update(ID3D11Device* device, PerspectiveTransform* pt, long long currenttime) //head_view should actually provide the vector from the camera to the center of the model
{
	model->UpdateCurrentTime(currenttime);
	model->UpdateIntersectionTest(pt);

	switch (mode)
	{
	case DisplayMode::Demonstration:
	{
		UpdateSliceBuffersDemo(device);
	}
	break;
	case DisplayMode::OrientationSlice:
	{
		//TRM_utils::debug("Mode is inherent_model_rotation slice.");
		OrientSliceAlongOrientation(device);
		//UpdateSliceBuffers(device); //This is called by orientslicealongorientation
	}
	break;
	case DisplayMode::LockedSlice:
	{
		//UpdateSliceBuffers(device); //This probably needs to be more efficient
		UpdateSliceBuffers2(device);
	}
	break;
	case DisplayMode::FloatingSlice:
	{

		OrientSliceTowardHead(pt); //These probably both need to go eventually..
		//UpdateSliceBuffers(device); //This probably needs to be more efficient
		UpdateSliceBuffers2(device);
	}
	break;
	default: //oblique view...
	{

	}
	break;
	}
}

void Medical_Volume::SetSliceOrientation(Anatomic_Orientation new_orientation)
{
	slice_orientation = new_orientation;
}

bool Medical_Volume::UpdateSliceBuffers(ID3D11Device* device, Slice_Orientation orientation)
{
	VertexType_tex* vertices;
	unsigned long* indices;

	// Set the number of vertices in the vertex array.
	int vertexCount = 4;

	// Set the number of indices in the index array.
	int indexCount = 12;

	// Create the vertex array.
	vertices = new VertexType_tex[vertexCount];
	if (!vertices)
	{
		return false;
	}

	// Create the index array.
	indices = new unsigned long[indexCount];
	if (!indices)
	{
		return false;
	}

	// Load the vertex array with data.
	switch (orientation)
	{
	case XY:
		vertices[0].texture = XMFLOAT3(0.0f, 1.0f, slice_status.current_texturespacedistance);
		vertices[1].texture = XMFLOAT3(0.0f, 0.0f, slice_status.current_texturespacedistance);
		vertices[2].texture = XMFLOAT3(1.0f, 0.0f, slice_status.current_texturespacedistance);
		vertices[3].texture = XMFLOAT3(1.0f, 1.0f, slice_status.current_texturespacedistance);
		break;
	case YZ:
		vertices[0].texture = XMFLOAT3(slice_status.current_texturespacedistance, 1.0f, 0.0f);
		vertices[1].texture = XMFLOAT3(slice_status.current_texturespacedistance, 0.0f, 0.0f);
		vertices[2].texture = XMFLOAT3(slice_status.current_texturespacedistance, 0.0f, 1.0f);
		vertices[3].texture = XMFLOAT3(slice_status.current_texturespacedistance, 1.0f, 1.0f);
		break;
	case XZ:
		vertices[0].texture = XMFLOAT3(0.0f, slice_status.current_texturespacedistance, 1.0f);
		vertices[1].texture = XMFLOAT3(0.0f, slice_status.current_texturespacedistance, 0.0f);
		vertices[2].texture = XMFLOAT3(1.0f, slice_status.current_texturespacedistance, 0.0f);
		vertices[3].texture = XMFLOAT3(1.0f, slice_status.current_texturespacedistance, 1.0f);
		break;
	}

	for (int n = 0; n <= 3; n++)
	{
		vertices[n].position = model->Texturespace_to_Modelspace(vertices[n].texture);
	}

	// Load the vertex array with data.
	/*
	vertices[0].position = XMFLOAT3(-1.0f, -1.0f, 0.0f);  // Bottom left.
	vertices[0].color = XMFLOAT4(0.0f, 1.0f, 0.0f, 1.0f);

	vertices[1].position = XMFLOAT3(0.0f, 1.0f, 0.0f);  // Top middle.
	vertices[1].color = XMFLOAT4(0.0f, 1.0f, 0.0f, 1.0f);

	vertices[2].position = XMFLOAT3(1.0f, -1.0f, 0.0f);  // Bottom right.
	vertices[2].color = XMFLOAT4(0.0f, 1.0f, 0.0f, 1.0f);
	*/

	// Load the index array with data.
	indices[0] = 0;  // Bottom left.
	indices[1] = 1;  // Top left.
	indices[2] = 2;  // Top right.

	indices[3] = 2;  // Top right.
	indices[4] = 3;  // Bottom right.
	indices[5] = 0;  // Bottom left.

	for (int n = 0; n <= 5; n++)
	{
		indices[6 + n] = indices[5 - n]; //Just render the opposite side of the polygon as well
	}

	XMFLOAT3 points_for_rim[4];
	for (int n = 0; n <= 3; n++)
	{
		points_for_rim[n] = vertices[n].position;
	}
	if (!UpdateSliceRimBuffers(device, points_for_rim, 4))
	{
		return false;
	}

	return mesh_slice.Update(device, vertices, vertexCount, indices, indexCount);
}

void Medical_Volume::OrientSliceTowardHead()
{
	SliceLocationParameters newstatus = slice_status;

	XMFLOAT3 zero = XMFLOAT3(0, 0, 0);
	XMVECTOR head_position = XMLoadFloat3(&zero);

	//First, create the plane in the XZ plane starting in model space. This allows us to take advantage of the already determined model transform from transitioner.

	newstatus.texture_plane[0] = XMFLOAT3(0, 0, 0); //Start at the origin
	newstatus.texture_plane[1] = XMFLOAT3(1, 0, 0);
	newstatus.texture_plane[2] = XMFLOAT3(0, 1, 0);

	//Load these XMFLOAT3 objects into XMVECTOR objects for transformation
	XMVECTOR v_plane[3];
	for (int n = 0; n <= 2; n++)
	{
		v_plane[n] = XMLoadFloat3(&newstatus.texture_plane[n]);
	}

	//Now rotate to face camera, first with the model rotation, then invert the camera transform...just like the model is done in the "UpdateCurrentTime" function
	Transform_Transition::TransformState current_state = model->GetCurrentTransform();

	XMVECTOR forward = XMLoadFloat3(&current_state.transform.inherent_model_rotation.forward);
	XMVECTOR up = XMLoadFloat3(&current_state.transform.inherent_model_rotation.up);
	XMMATRIX modelRotation = XMMatrixLookAtRH(head_position, forward, up);
	XMMATRIX invertmodelRotation = XMMatrixInverse(nullptr, modelRotation);

	forward = XMLoadFloat3(&current_state.transform.current_head_view.forward);
	up = XMLoadFloat3(&current_state.transform.current_head_view.up);
	XMMATRIX cameratransform1 = XMMatrixLookAtRH(head_position, forward, up);
	XMMATRIX invertcameratransform1 = XMMatrixInverse(nullptr, cameratransform1);

	//forward = XMLoadFloat3(&slice_status.cam_adjustment.forward);
	//up = XMLoadFloat3(&slice_status.cam_adjustment.up);
	//XMMATRIX cameratransform2 = XMMatrixLookAtRH(head_position, forward, up);
	//XMMATRIX invertcameratransform2 = XMMatrixInverse(nullptr, cameratransform2);

	//TRM_utils::debug("Reorienting slice by camera view");
	//TRM_utils::debug("Cam adjustment 1 forward: " + DXMathHelper::xmfloat3_tostring(current_state.transform.camera.forward));
	//TRM_utils::debug("Cam adjustment 1 up: " + DXMathHelper::xmfloat3_tostring(current_state.transform.camera.up));
	//TRM_utils::debug("Cam adjustment 2 forward: " + DXMathHelper::xmfloat3_tostring(slice_status.cam_adjustment.forward));
	//TRM_utils::debug("Cam adjustment 2 up: " + DXMathHelper::xmfloat3_tostring(slice_status.cam_adjustment.up));

	XMMATRIX totaltransform = XMMatrixIdentity();

	//Confirmed working when placed BEFORE invertmodelrotation
	totaltransform = XMMatrixMultiply(totaltransform, slice_status.cam_adjustment.GetInverseRotationTransform()); //Perform the inverse of the camera transform the last time the slice was set to face the camera.
	//Confirmed working when placed AFTER invertcameratransform2
	totaltransform = XMMatrixMultiply(totaltransform, cameratransform1); //Perform the current camera transform
	//Confirmed working when alone.
	totaltransform = XMMatrixMultiply(totaltransform, invertmodelRotation); //Invert the model transform. This "undoes" the model rotation, which we don't want to impose upon the slice


	for (int n = 0; n <= 2; n++)
	{
		v_plane[n] = XMVector3Transform(v_plane[n], totaltransform);

		XMStoreFloat3(&newstatus.texture_plane[n], v_plane[n]);

		//Now convert to texturespace and calculate maximum distances to corners
		newstatus.texture_plane[n] = model->Modelspace_to_Texturespace(newstatus.texture_plane[n]);
	}

	//Get the plane normal
	XMFLOAT3 cross[2];
	cross[0] = DXMathHelper::xmfloat3_component_subtract(newstatus.texture_plane[1], newstatus.texture_plane[0]);
	cross[1] = DXMathHelper::xmfloat3_component_subtract(newstatus.texture_plane[2], newstatus.texture_plane[0]);
	DXMathHelper::xmfloat3_cross(cross[1], cross[0], &newstatus.texture_plane_normal);

	newstatus.texture_plane_normal = DXMathHelper::xmfloat3_norm(newstatus.texture_plane_normal); //Normalize the resulting cross product to get the normal

	float min_distance = FLT_MAX;
	float max_distance = -FLT_MAX;
	for (int x = 0; x <= 1; x++)
	{
		for (int y = 0; y <= 1; y++)
		{
			for (int z = 0; z <= 1; z++)
			{
				XMFLOAT3 corner = XMFLOAT3((float)x, (float)y, (float)z);
				float distance = DXMathHelper::xmfloat3_dot(newstatus.texture_plane_normal, corner); //equals distance between corner and plane. most negative and most positive ones represent the scrolling extremes
				if (distance > max_distance) { max_distance = distance; }
				if (distance < min_distance) { min_distance = distance; }

				//TRM_utils::debug("Corner " + TRM_utils::tostring((long long)index) + " = " + TRM_utils::tostring(distances[index]));
			}
		}
	}

	//Finally, store resulting distances and the plane
	newstatus.slice_displacement_low = min_distance;
	newstatus.slice_displacement_high = max_distance;

	slice_status = newstatus;
}

void Medical_Volume::OrientSliceTowardHead(PerspectiveTransform* pt)
{
	if (pt)
	{
		//slice_status.cam_adjustment = head_view;
		//memcpy(&(slice_status.cam_adjustment), pt, sizeof(PerspectiveTransform));
		slice_status.cam_adjustment = *pt;
		OrientSliceTowardHead();
	}
}

void Medical_Volume::OrientSliceAlongOrientation(ID3D11Device * device)
{
	XMFLOAT3 texturespaceplane[3];
	switch (slice_orientation)
	{
	case Anatomic_Orientation::Default:
		texturespaceplane[0] = XMFLOAT3(0, 0, slice_status.current_texturespacedistance);
		texturespaceplane[1] = XMFLOAT3(1, 0, slice_status.current_texturespacedistance);
		texturespaceplane[2] = XMFLOAT3(0, 1, slice_status.current_texturespacedistance);
		UpdateSliceBuffers(device, texturespaceplane);
		break;
	case Anatomic_Orientation::Bottom:
		texturespaceplane[0] = XMFLOAT3(0, slice_status.current_texturespacedistance, 0);
		texturespaceplane[1] = XMFLOAT3(1, slice_status.current_texturespacedistance, 0);
		texturespaceplane[2] = XMFLOAT3(0, slice_status.current_texturespacedistance, 1);
		UpdateSliceBuffers(device, texturespaceplane);
		break;
	case Anatomic_Orientation::Side:
		texturespaceplane[0] = XMFLOAT3(slice_status.current_texturespacedistance, 0, 0);
		texturespaceplane[1] = XMFLOAT3(slice_status.current_texturespacedistance, 1, 0);
		texturespaceplane[2] = XMFLOAT3(slice_status.current_texturespacedistance, 0, 1);
		UpdateSliceBuffers(device, texturespaceplane);
		break;
	default:
		UpdateSliceBuffers(device);
		break;
	}
}

bool Medical_Volume::UpdateSliceBuffers(ID3D11Device * device, XMFLOAT3 texturespaceplane[3])
{
	//Define all the lines on the side of the 3D texture to find their intersections with the plane
	XMFLOAT3 lines[12][2];
	float one;
	float two;
	for (int n = 0; n <= 3; n++)
	{
		one = 0.0;
		two = 0.0;
		if (n == 1 || n == 3) { one = 1.0; }
		if (n == 2 || n == 3) { two = 1.0; }
		//x lines
		lines[n][0] = XMFLOAT3(0.0, two, one);
		lines[n][1] = XMFLOAT3(1.0, two, one);
		//y lines
		lines[n + 4][0] = XMFLOAT3(one, 0.0, two);
		lines[n + 4][1] = XMFLOAT3(one, 1.0, two);
		//z lines
		lines[n + 8][0] = XMFLOAT3(one, two, 0.0);
		lines[n + 8][1] = XMFLOAT3(one, two, 1.0);
	}

	//Iterate through, finding the intersections and storing them.
	//Store their distances along the lines as well to pick the ones that are inside the cube.
	XMFLOAT3 results[12];
	float distances[12];
	for (int n = 0; n <= 11; n++)
	{
		if (DXMathHelper::LinePlaneIntersection(lines[n], texturespaceplane, &results[n]))
		{
			float d[3];
			distances[n] = 0;
			DXMathHelper::xmfloat3_to_float3(results[n], d);
			for (int m = 0; m <= 2; m++) {
				if (d[m] >= 1.0) {
					d[m] = d[m] - 1.0f;
					if (distances[n] < d[m]) { distances[n] = d[m]; }
				}
				if (d[m] <= 0.0) {
					d[m] = -d[m];
					if (distances[n] < d[m]) { distances[n] = d[m]; }
				}
			}
		}
		else
		{
			distances[n] = FLT_MAX;
		}
	}

	//Get rid of exact duplicates. This is a problem at the corners
	for (int n = 0; n <= 10; n++)
	{
		for (int m = n + 1; m <= 11; m++)
		{
			if (results[n].x == results[m].x && results[n].y == results[m].y && results[n].z == results[m].z)
			{
				results[m].x = NAN;
				results[m].y = NAN;
				results[m].z = NAN;
				distances[m] = FLT_MAX;
			}
		}
	}

	//Sort the indices based on their distance from the nearest corner of the cube.
	//This will preferentially find the ones inside the cube.
	int sorted_indices[12];
	for (int n = 0; n <= 11; n++)
	{
		sorted_indices[n] = n;
	}
	int index = 0;
	while (index <= 10)
	{
		if (distances[sorted_indices[index]] <= distances[sorted_indices[index + 1]])
		{
			index++;
		}
		else
		{
			int holder = sorted_indices[index];
			sorted_indices[index] = sorted_indices[index + 1];
			sorted_indices[index + 1] = holder;
			index = 0;
		}
	}

	//Count good points
	int goodpoints = 0;
	for (int n = 0; n <= 11; n++)
	{
		if (!isnan<float>(distances[sorted_indices[n]]) && distances[sorted_indices[n]] != FLT_MAX)
		{
			goodpoints++;
		}
	}

	if (goodpoints < 3)
	{
		TRM_utils::debug("Not enough good points.");
		return false;
	}

	if (goodpoints > 3)
	{
		//Figure out the right order for rendering two non-overlapping triangles
		float farthest = 0.0;
		int farthest_index = 0;
		for (int n = 1; n <= 3; n++)
		{
			XMFLOAT3 test = DXMathHelper::xmfloat3_component_subtract(results[sorted_indices[n]], results[sorted_indices[0]]);
			float dist = DXMathHelper::xmfloat3_length(test);
			if (dist > farthest)
			{
				farthest = dist;
				farthest_index = n;
			}
		}
		if (farthest_index != 2)
		{
			int hold = sorted_indices[2];
			sorted_indices[2] = sorted_indices[farthest_index];
			sorted_indices[farthest_index] = hold;
		}
	}

	VertexType_tex* vertices;
	unsigned long* indices;

	// Set the number of vertices in the vertex array.
	int vertexCount = goodpoints;

	// Set the number of indices in the index array.
	int indexCount;
	if (goodpoints == 3)
	{
		indexCount = 3;
	}
	else
	{
		indexCount = 6;
	}
	indexCount *= 2;

	// Create the vertex array.
	vertices = new VertexType_tex[vertexCount];
	if (!vertices)
	{
		return false;
	}

	// Create the index array.
	indices = new unsigned long[indexCount];
	if (!indices)
	{
		return false;
	}

	XMFLOAT3* points_for_rim = new XMFLOAT3[goodpoints];
	for (int n = 0; n < goodpoints; n++)
	{
		vertices[n].texture = results[sorted_indices[n]];
		vertices[n].position = model->Texturespace_to_Modelspace(vertices[n].texture);
		points_for_rim[n] = vertices[n].position;
	}

	// Load the index array with data.
	indices[0] = 0;  // Bottom left.
	indices[1] = 1;  // Top left.
	indices[2] = 2;  // Top right.

	if (goodpoints > 3)
	{
		indices[3] = 2;  // Top right.
		indices[4] = 3;  // Bottom right.
		indices[5] = 0;  // Bottom left.
	}

	for (int n = 0; n < (indexCount / 2); n++)
	{
		indices[(indexCount / 2) + n] = indices[(indexCount / 2) - n - 1]; //Just render the opposite side of the polygon as well
	}

	if (!UpdateSliceRimBuffers(device, points_for_rim, goodpoints))
	{
		return false;
	}

	delete[] points_for_rim;

	return mesh_slice.Update(device, vertices, vertexCount, indices, indexCount);
}

bool Medical_Volume::UpdateSliceBuffers(ID3D11Device * device)
{
	float displacement_distance = (slice_status.slice_displacement_high - slice_status.slice_displacement_low)*slice_status.current_texturespacedistance + slice_status.slice_displacement_low;

	XMFLOAT3 displacement = DXMathHelper::xmfloat3_component_multiply(slice_status.texture_plane_normal, displacement_distance);

	XMFLOAT3 texturespaceplane[3];
	for (int n = 0; n <= 2; n++)
	{
		texturespaceplane[n] = DXMathHelper::xmfloat3_component_add(slice_status.texture_plane[n], displacement);
	}

	return UpdateSliceBuffers(device, texturespaceplane);
}

bool Medical_Volume::UpdateSliceBuffers2(ID3D11Device* device)
{
	//Define the plane
	//XMVECTOR v_planenormal = XMLoadFloat3(&slice_status.cam_adjustment.forward);
	//float displacement_distance = slice_status.current_texturespacedistance*(slice_status.slice_displacement_high - slice_status.slice_displacement_low) + slice_status.slice_displacement_low;
	//XMFLOAT3 planepoint = DXMathHelper::xmfloat3_component_multiply(slice_status.cam_adjustment.forward, displacement_distance);
	//XMVECTOR v_planepoint = XMLoadFloat3(&slice_status.cam_adjustment.forward);
	//XMVECTOR plane = XMPlaneFromPointNormal(v_planepoint, v_planenormal);

	float displacement_distance = (slice_status.slice_displacement_high - slice_status.slice_displacement_low)*slice_status.current_texturespacedistance + slice_status.slice_displacement_low;
	XMFLOAT3 displacement = DXMathHelper::xmfloat3_component_multiply(slice_status.texture_plane_normal, displacement_distance);
	XMVECTOR planepoints[3];
	for (int n = 0; n < 3; n++)
	{
		XMFLOAT3 point = DXMathHelper::xmfloat3_component_add(slice_status.texture_plane[n], displacement);
		planepoints[n] = XMLoadFloat3(&point);
	}
	XMVECTOR plane = XMPlaneFromPoints(planepoints[0], planepoints[1], planepoints[2]);
	XMVECTOR v_planenormal = XMLoadFloat3(&slice_status.texture_plane_normal);

	//Define all the lines on the side of the 3D texture to find their intersections with the plane
	XMVECTOR v_lines[12][2];
	float one;
	float two;
	for (int n = 0; n <= 3; n++)
	{
		XMFLOAT3 point;
		one = 0.0;
		two = 0.0;
		if (n == 1 || n == 3) { one = 1.0; }
		if (n == 2 || n == 3) { two = 1.0; }
		//x lines
		point = XMFLOAT3(0.0, two, one);
		v_lines[n][0] = XMLoadFloat3(&point);
		point = XMFLOAT3(1.0, two, one);
		v_lines[n][1] = XMLoadFloat3(&point);
		//y lines
		point = XMFLOAT3(one, 0.0, two);
		v_lines[n + 4][0] = XMLoadFloat3(&point);
		point = XMFLOAT3(one, 1.0, two);
		v_lines[n + 4][1] = XMLoadFloat3(&point);
		//z lines
		point = XMFLOAT3(one, two, 0.0);
		v_lines[n + 8][0] = XMLoadFloat3(&point);
		point = XMFLOAT3(one, two, 1.0);
		v_lines[n + 8][1] = XMLoadFloat3(&point);
	}

	//Now find all intersections between the plane and the lines
	std::list<intersection> intersections;
	for (int n = 0; n < 12; n++)
	{
		XMVECTOR v_result = XMPlaneIntersectLine(plane, v_lines[n][0], v_lines[n][1]);
		XMFLOAT3 result;
		XMStoreFloat3(&result, v_result);
		//Only store the intersection if the plane isn't parallel to the line
		if (result.x != NAN && result.y != NAN && result.z != NAN)
		{
			XMVECTOR v_line_length_vec = XMVectorSubtract(v_lines[n][1], v_lines[n][0]);
			XMVECTOR v_int_length_vec = XMVectorSubtract(v_result, v_lines[n][0]);
			XMVECTOR dot = XMVector3Dot(v_int_length_vec, v_line_length_vec);
			float dotproduct;
			XMStoreFloat(&dotproduct, dot);
			XMVECTOR v_line_length = XMVector3Length(v_line_length_vec);
			//XMVECTOR v_int_length = XMVector3Length(v_int_length_vec);
			float line_length;
			//float int_length;
			XMStoreFloat(&line_length, v_line_length);
			//XMStoreFloat(&int_length, v_int_length);

			//Only store the intersection if it's inside the cube
			if (dotproduct >= 0 && dotproduct <= line_length)
			{
				intersection new_int;
				new_int.location = result;

				intersections.push_back(new_int);
			}
		}
	}

	if (intersections.size() <= 2) { return false; }

	//Now that all valid intersections are known, define the center
	intersection center; //Add the average of the vertices to render like a fan
	for each(intersection i in intersections)
	{
		center.location = DXMathHelper::xmfloat3_component_add(center.location, i.location);
	}
	center.location = DXMathHelper::xmfloat3_component_divide(center.location, (float)intersections.size());
	center.angle = 0;

	XMVECTOR v_center = XMLoadFloat3(&center.location);
	XMVECTOR first_for_comp = XMLoadFloat3(&intersections.front().location);
	XMVECTOR plane_angle_comparison = XMVectorSubtract(first_for_comp, v_center);
	XMVECTOR v_complength = XMVector3Length(plane_angle_comparison);
	float complength;
	XMStoreFloat(&complength, v_complength);
	XMVECTOR plane_cross_comparison = XMLoadFloat3(&slice_status.texture_plane_normal);
	//TRM_utils::debug("Plane cross = " + DXMathHelper::xmfloat3_tostring(slice_status.texture_plane_normal));
	for (std::list<intersection>::iterator it = intersections.begin(); it != intersections.end(); it++)
	{
		XMVECTOR this_location = XMLoadFloat3(&(it->location));
		//TRM_utils::debug("Accepted result = " + DXMathHelper::xmfloat3_tostring(result));
		XMVECTOR v_result_subtracted = XMVector3Normalize(XMVectorSubtract(this_location, v_center));
		//XMVECTOR v_angle = XMVector3AngleBetweenVectors(v_result_subtracted, plane_angle_comparison);
		XMVECTOR v_dot = XMVector3Dot(plane_angle_comparison, v_result_subtracted);
		float comparison_dot;
		XMStoreFloat(&comparison_dot, v_dot);
		//TRM_utils::debug("Comparison dot = " + TRM_utils::tostring(comparison_dot));

		XMVECTOR v_cross = XMVector3Cross(plane_angle_comparison, v_result_subtracted);
		XMVECTOR v_cross_dot = XMVector3Dot(plane_cross_comparison, v_cross);
		float comparison_cross_dot;
		XMStoreFloat(&comparison_cross_dot, v_cross_dot);
		//TRM_utils::debug("Comparison cross dot = " + TRM_utils::tostring(comparison_cross_dot));

		//if (comparison_cross_dot < 0) { comparison_dot *= -1.0f; } //Need to do this to put a sign on the angles.
		if (comparison_cross_dot < 0) { comparison_dot = -comparison_dot + complength * 2; } //Need to do this to put a sign on the angles.

		it->angle = comparison_dot;
	}

	//Now need to sort the intersections based on their angle with respect to camera up.
	intersections.sort(intersection::intersection_comparison);
	//Then put center in front of the list
	intersections.push_front(center);

	std::vector<VertexType_tex> vertices;
	std::vector<unsigned long> indices;

	//TRM_utils::debug(TRM_utils::tostring(intersections.size()) + " intersections:");
	int n = 0;
	for each(intersection i in intersections)
	{
		//TRM_utils::debug("Location " + DXMathHelper::xmfloat3_tostring(i.location) + ", Angle " + TRM_utils::tostring(i.angle));
		VertexType_tex newvert;
		newvert.texture = i.location;
		newvert.position = model->Texturespace_to_Modelspace(i.location);
		//newvert.position=i.location;
		//newvert.texture = Modelspace_to_Texturespace(newvert.position);
		vertices.push_back(newvert);

		if (n >= 2)
		{
			//Next triangle
			indices.push_back(0);
			indices.push_back(n - 1);
			indices.push_back(n);

			indices.push_back(0);
			indices.push_back(n);
			indices.push_back(n - 1);
		}

		if (n == intersections.size() - 1)
		{
			//This is the last triangle, so connect back to the first triangle like a triangle fan
			indices.push_back(0);
			indices.push_back(n);
			indices.push_back(1);

			indices.push_back(0);
			indices.push_back(1);
			indices.push_back(n);
		}

		n++;
	}

	XMFLOAT3* rimpoints = new XMFLOAT3[vertices.size() - 1]; //Don't inlcude the first vertex in rimpoints. It's the center.

	for (int m = 1; m < (int)vertices.size(); m++) //Don't inlcude the first vertex in rimpoints. It's the center.
	{
		rimpoints[m - 1] = vertices[m].position;
		//TRM_utils::debug("Rimpoints: " + DXMathHelper::xmfloat3_tostring(rimpoints[m-1]));
	}
	if (!UpdateSliceRimBuffers(device, rimpoints, vertices.size() - 1))//Don't inlcude the first vertex in rimpoints. It's the center.
	{
		return false;
	}

	delete[] rimpoints;

	return mesh_slice.Update(device, vertices, indices);
}

void Medical_Volume::TexturespaceDistanceDelta(float texturespacedistance_delta)
{
	slice_status.current_texturespacedistance += texturespacedistance_delta;
	if (slice_status.current_texturespacedistance > 1.0) { slice_status.current_texturespacedistance = 1.0; }
	else if (slice_status.current_texturespacedistance < 0.0) { slice_status.current_texturespacedistance = 0.0; }
}

bool Medical_Volume::UpdateSliceBuffersDemo(ID3D11Device * device)
{

	int thismillis = TRM_utils::millis();
	float interval = (float)(thismillis - lastmillis);
	if (lastmillis == 0) { interval = 0.0; }
	lastmillis = thismillis;

	float rate = (float)(1.0 / 2.0 / 1000.00); //iterate through a section once every x seconds;

	sectionfraction += rate*interval;

	while (sectionfraction > 1.00)
	{
		sectionfraction -= 1.0;
		demosection++;
	}
	//if (demosection > 5) { demosection = 0; }
	XMFLOAT3 plane[3];
	XMFLOAT3 init;
	XMFLOAT3 final;

	slice_status.current_texturespacedistance = (float)(1.0 - cos(sectionfraction*DXMathHelper::PI / 2));

	//TRM_utils::debug(TRM_utils::tostring(section_sinusoidal));
	std::string debug;
	//demosection = 0;
	switch (demosection)
	{
	case 0: //XY
		mesh_3Dcursor.rendering_on = false;
		UpdateSliceBuffers(device, XY);
		break;
	case 1: //XY rotate to XZ
		mesh_3Dcursor.rendering_on = true;
		plane[0] = XMFLOAT3(0.0, 0.0, 1.0);
		plane[2] = XMFLOAT3(1.0, 0.0, 1.0);
		init = XMFLOAT3(0.0, 1.0, 1.0);
		final = XMFLOAT3(0.0, 0.0, 0.0);
		plane[1] = DXMathHelper::xmfloat3_component_average(init, final, sectionfraction);
		UpdateSliceBuffers(device, plane); //This needs to be provided in texture space
		for (int n = 0; n <= 2; n++)
		{
			plane[n] = model->Texturespace_to_Modelspace(plane[n]);
		}
		Update3DcursorBuffers(device, 3, plane, democursorsize); //This needs to be provided in real space
		break;
	case 2: //XZ
		mesh_3Dcursor.rendering_on = false;
		UpdateSliceBuffers(device, XZ);
		break;
	case 3: //XZ rotate to YZ
		mesh_3Dcursor.rendering_on = true;
		plane[0] = XMFLOAT3(0.0, 1.0, 0.0);
		plane[2] = XMFLOAT3(0.0, 1.0, 1.0);
		init = XMFLOAT3(1.0, 1.0, 0.0);
		final = XMFLOAT3(0.0, 0.0, 0.0);
		plane[1] = DXMathHelper::xmfloat3_component_average(init, final, sectionfraction);
		UpdateSliceBuffers(device, plane); //This needs to be provided in texture space
		for (int n = 0; n <= 2; n++)
		{
			plane[n] = model->Texturespace_to_Modelspace(plane[n]);
		}
		Update3DcursorBuffers(device, 3, plane, democursorsize); //This needs to be provided in real space
		break;
	case 4: //YZ
		mesh_3Dcursor.rendering_on = false;
		UpdateSliceBuffers(device, YZ);
		break;
	case 5: //YZ rotate to XY
		mesh_3Dcursor.rendering_on = true;
		plane[0] = XMFLOAT3(1.0, 0.0, 0.0);
		plane[2] = XMFLOAT3(1.0, 1.0, 0.0);
		init = XMFLOAT3(1.0, 1.0, 1.0);
		final = XMFLOAT3(0.0, 1.0, 0.0);
		plane[1] = DXMathHelper::xmfloat3_component_average(init, final, sectionfraction);
		UpdateSliceBuffers(device, plane); //This needs to be provided in texture space
		for (int n = 0; n <= 2; n++)
		{
			plane[n] = model->Texturespace_to_Modelspace(plane[n]);
		}
		Update3DcursorBuffers(device, 3, plane, democursorsize); //This needs to be provided in real space
		break;
	default:
		demosection = 0;
		break;
	}
	return true;
}

bool Medical_Volume::UpdateSliceRimBuffers(ID3D11Device * device)
{
	//TRM_utils::debug("Updating slice rim buffers with 4 points set to 0.");
	XMFLOAT3 points[4];
	for (int n = 0; n <= 3; n++)
	{
		points[n] = XMFLOAT3(0, 0, 0);
	}
	return UpdateSliceRimBuffers(device, points, 4);
}

bool Medical_Volume::UpdateSliceRimBuffers(ID3D11Device * device, XMFLOAT3* points, int point_count)
{
	//TRM_utils::debug("Updating slice rim buffers with " + TRM_utils::tostring(point_count) + " points.");
	VertexType_col* vertices;
	unsigned long* indices;

	// Set the number of vertices in the vertex array.
	int vertexCount = point_count;

	// Set the number of indices in the index array.
	int indexCount = point_count * 2;

	// Create the vertex array.
	vertices = new VertexType_col[vertexCount];
	if (!vertices)
	{
		return false;
	}

	// Create the index array.
	indices = new unsigned long[indexCount];
	if (!indices)
	{
		return false;
	}

	// Load the vertex array with data.

	for (int n = 0; n < point_count; n++)
	{
		vertices[n].position = points[n];
		vertices[n].color = XMFLOAT4(1.0, 1.0, 1.0, 1.0);

		indices[n * 2] = n;
		indices[n * 2 + 1] = n + 1;
	}
	indices[indexCount - 1] = 0; //Change the last index to zero to complete the rim

	return mesh_slicerim.Update(device, vertices, vertexCount, indices, indexCount);
}

void Medical_Volume::ReleaseResources()
{
	mesh_slice.Release();

	mesh_cube.Release();

	t3D->ReleaseResources();

	model->ReleaseResources();

	raycaster.ReleaseResources();
}

bool Medical_Volume::Initialize(ID3D11Device * device, HWND hwnd, char * textureFilename)
{
	bool result;

	sampler = CreateSamplerState(device);

	//Initialize the shaders
	result = c_shader->Initialize(device, hwnd);
	if (!result)
	{
		TRM_utils::debug("Could not initialize the color shader object.");
		return false;
	}

	// Initialize the texture shader object.
	result = t_shader->Initialize(device, hwnd, sampler);
	if (!result)
	{
		TRM_utils::debug("Could not initialize the texture shader object.");
		return false;
	}

	// Load the texture for this model.
	TRM_utils::debug("Loading texture.");
	result = LoadTexture(device, textureFilename);
	if (!result)
	{
		return false;
	}

	InitializeSpatialModel(device, 1.0f, true);

	UpdateSliceBuffers(device, Slice_Orientation::XY);
	UpdateCubeBuffers(device);
	UpdateAxesBuffers(device, 100);
	Update3DcursorBuffers(device, model->GetObjectCenter(), 20);
	UpdateSliceRimBuffers(device);
	BuildOrientationPairs();

	m_loadingComplete = true;

	return true;
}

bool Medical_Volume::Initialized()
{
	return m_loadingComplete;
}

bool Medical_Volume::Render(ID3D11DeviceContext* deviceContext, const XMMATRIX& worldMatrix, const XMMATRIX& viewMatrix, const XMMATRIX& projectionMatrix)
{
	bool result;

	//Load window buffers
	deviceContext->PSSetConstantBuffers(0, 1, t3D->get_windowbuffer_pp());
	// Put the model vertex and index buffers on the graphics pipeline to prepare them for drawing.

	// Render the model using the texture shader.
	if (true)
	{
		result = t_shader->PushToContext(deviceContext, worldMatrix, viewMatrix, projectionMatrix, GetTexture()->get_textureview_p());
		if (!result)
		{
			return false;
		}
		mesh_slice.Render(deviceContext, 1);
	}

	result = c_shader->PushToContext(deviceContext, worldMatrix, viewMatrix, projectionMatrix);
	if (!result)
	{
		return false;
	}
	mesh_slicerim.Render(deviceContext, 1);
	mesh_cube.Render(deviceContext, 1);
	mesh_3Dcursor.Render(deviceContext, 1);
	mesh_axes.Render(deviceContext, 1);

	return true;
}

void Medical_Volume::EnableRendering()
{
	rendering_enabled = true;
}

void Medical_Volume::DisableRendering()
{
	rendering_enabled = false;
}

bool Medical_Volume::RenderingEnabled()
{
	return rendering_enabled;
}

void Medical_Volume::InitializeSpatialModel(ID3D11Device* device, float scale, bool modelspace_is_righthanded)
{
	TRM_utils::debug("Configuring spatial model.");

	SpatialModel* old_model = this->model;

	SpatialConfiguration::ModelTypes type = this->t3D->volumedata.GetSpatialConfiguration()->GetType();
	switch (type)
	{
	case SpatialConfiguration::ModelTypes::RegularGrid:
		this->model = CreateRegularGridModel(device, scale, modelspace_is_righthanded); //This application was based on a right handed example, but this should probably be a global variable or something.
		break;
	case  SpatialConfiguration::ModelTypes::SectionedPyramid:
		this->model = CreateSectionedPyramidModel(device, scale, modelspace_is_righthanded); //This application was based on a right handed example, but this should probably be a global variable or something.
		break;
	default:
		TRM_utils::debug("Unrecognized model type.");
	}

	if (old_model)
	{
		delete old_model;
	}

	update_positions = true;
}

SpatialModel* Medical_Volume::CreateRegularGridModel(ID3D11Device * device, float scale, bool modelspace_is_righthanded)
{
	RegularGridConfiguration* config = (RegularGridConfiguration*)this->t3D->volumedata.GetSpatialConfiguration();

	//Initialize the RegularGrid parent class using the t3D->volumedata information
	RegularGrid::RegularGridSpatialParameters spatial_parameters;
	spatial_parameters.model_voxelcounts[0] = this->t3D->volumedata.width;
	spatial_parameters.model_voxelcounts[1] = this->t3D->volumedata.height;
	spatial_parameters.model_voxelcounts[2] = this->t3D->volumedata.depth;

	spatial_parameters.model_voxeldimensions = config->voxeldimensions;
	spatial_parameters.model_directions[0] = config->column_direction;
	spatial_parameters.model_directions[1] = config->row_direction;
	spatial_parameters.model_directions[2] = config->depth_direction;
	spatial_parameters.model_origin = this->t3D->volumedata.position;
	spatial_parameters.scale_ratio = scale;
	spatial_parameters.modelspace_is_righthanded = modelspace_is_righthanded; //DirectX conventionally uses left handed, but this application is based on an example that used a right handed coordinate system.

	RegularGrid* rg = new RegularGrid();

	rg->InitializeSpatialModel(device, spatial_parameters);

	return rg;
}

SpatialModel* Medical_Volume::CreateSectionedPyramidModel(ID3D11Device * device, float scale, bool modelspace_is_righthanded)
{
	SectionedPyramidConfiguration* config = (SectionedPyramidConfiguration*)this->t3D->volumedata.GetSpatialConfiguration();

	//Initialize the RegularGrid parent class using the t3D->volumedata information
	RegularGrid::RegularGridSpatialParameters spatial_parameters;
	spatial_parameters.model_voxelcounts[0] = this->t3D->volumedata.width;
	spatial_parameters.model_voxelcounts[1] = this->t3D->volumedata.height;
	spatial_parameters.model_voxelcounts[2] = this->t3D->volumedata.depth;

	spatial_parameters.model_voxeldimensions = XMFLOAT3(
		config->near_dimensions.x / this->t3D->volumedata.width,
		config->height / this->t3D->volumedata.height,
		config->near_dimensions.y / this->t3D->volumedata.depth);
	spatial_parameters.model_directions[0] = XMFLOAT3(1, 0, 0);
	spatial_parameters.model_directions[1] = XMFLOAT3(0, 1, 0);
	spatial_parameters.model_directions[2] = XMFLOAT3(0, 0, 1);
	spatial_parameters.model_origin = this->t3D->volumedata.position;
	spatial_parameters.scale_ratio = scale;
	spatial_parameters.modelspace_is_righthanded = modelspace_is_righthanded; //DirectX conventionally uses left handed, but this application is based on an example that used a right handed coordinate system.

	RegularGrid* rg = new RegularGrid();

	rg->InitializeSpatialModel(device, spatial_parameters);

	return rg;
}

bool Medical_Volume::UpdateCubeBuffers(ID3D11Device * device)
{
	VertexType_col* vertices;
	unsigned long* indices;

	// Set the number of vertices in the vertex array.
	int vertexCount = 8;

	// Set the number of indices in the index array.
	int indexCount = 24;

	// Create the vertex array.
	vertices = new VertexType_col[vertexCount];
	if (!vertices)
	{
		return false;
	}

	// Create the index array.
	indices = new unsigned long[indexCount];
	if (!indices)
	{
		return false;
	}

	// Load the vertex array with data.

	vertices[0].position = XMFLOAT3(0.0f, 1.0f, 0.0);
	vertices[1].position = XMFLOAT3(0.0f, 0.0f, 0.0);
	vertices[2].position = XMFLOAT3(1.0f, 0.0f, 0.0);
	vertices[3].position = XMFLOAT3(1.0f, 1.0f, 0.0);
	vertices[4].position = XMFLOAT3(0.0f, 1.0f, 1.0);
	vertices[5].position = XMFLOAT3(0.0f, 0.0f, 1.0);
	vertices[6].position = XMFLOAT3(1.0f, 0.0f, 1.0);
	vertices[7].position = XMFLOAT3(1.0f, 1.0f, 1.0);

	for (int n = 0; n <= 7; n++)
	{
		//Now convert to real space.
		vertices[n].position = model->Texturespace_to_Modelspace(vertices[n].position);
		//Give it a color.
		vertices[n].color = XMFLOAT4(0.5f, 0.5f, 0.5f, 0.5f);
	}

	indices[0] = 0;
	indices[1] = 1;
	indices[2] = 1;
	indices[3] = 2;
	indices[4] = 2;
	indices[5] = 3;
	indices[6] = 0;
	indices[7] = 3;

	indices[8] = 0;
	indices[9] = 4;
	indices[10] = 1;
	indices[11] = 5;
	indices[12] = 2;
	indices[13] = 6;
	indices[14] = 3;
	indices[15] = 7;

	for (int n = 16; n <= 23; n++)
	{
		indices[n] = indices[n - 16] + 4;
	}

	return mesh_cube.Update(device, vertices, vertexCount, indices, indexCount);
}

bool Medical_Volume::Update3DcursorBuffers(ID3D11Device * device, XMFLOAT3 point, float size)
{
	XMFLOAT3 points[1];
	points[0] = point;
	return Update3DcursorBuffers(device, 1, points, size);
}

bool Medical_Volume::Update3DcursorBuffers(ID3D11Device * device, int numberofcursors, XMFLOAT3* points, float size)
{
	std::vector<XMFLOAT4> colors(numberofcursors);
	for (auto it = colors.begin(); it != colors.end(); it++)
	{
		*it = XMFLOAT4(1, 0, 0, 1);
	}
	return Update3DcursorBuffers(device, numberofcursors, points, colors.data(), size);
}

bool Medical_Volume::Update3DcursorBuffers(ID3D11Device * device, int numberofcursors, XMFLOAT3 * points, XMFLOAT4 * colors, float size)
{
	VertexType_col* vertices;
	unsigned long* indices;

	// Set the number of vertices in the vertex array.
	int vertexCount = 6 * numberofcursors;

	// Set the number of indices in the index array.
	int indexCount = 6 * numberofcursors;

	// Create the vertex array.
	vertices = new VertexType_col[vertexCount];
	if (!vertices)
	{
		return false;
	}

	// Create the index array.
	indices = new unsigned long[indexCount];
	if (!indices)
	{
		return false;
	}

	// Load the vertex array with data.
	for (int cursor = 0; cursor < numberofcursors; cursor++)
	{
		int cursoroffset = cursor * 6;
		for (int n = 0; n <= 5; n++)
		{
			vertices[cursoroffset + n].position = points[cursor];
			//TRM_utils::debug("Vertex position = " + 	TRM_utils::tostring(vertices[cursoroffset + n].position.x) + "," + TRM_utils::tostring(vertices[cursoroffset + n].position.y) + "," +	TRM_utils::tostring(vertices[cursoroffset + n].position.z) + ",");
			vertices[cursoroffset + n].color = colors[cursor];
		}

		vertices[cursoroffset + 0].position.x += size;
		vertices[cursoroffset + 1].position.x -= size;

		vertices[cursoroffset + 2].position.y += size;
		vertices[cursoroffset + 3].position.y -= size;

		vertices[cursoroffset + 4].position.z += size;
		vertices[cursoroffset + 5].position.z -= size;

		indices[cursoroffset + 0] = cursoroffset + 0;
		indices[cursoroffset + 1] = cursoroffset + 1;
		indices[cursoroffset + 2] = cursoroffset + 2;
		indices[cursoroffset + 3] = cursoroffset + 3;
		indices[cursoroffset + 4] = cursoroffset + 4;
		indices[cursoroffset + 5] = cursoroffset + 5;
	}
	return mesh_3Dcursor.Update(device, vertices, vertexCount, indices, indexCount);
}

bool Medical_Volume::UpdateAxesBuffers(ID3D11Device * device, float size)
{
	VertexType_col* vertices;
	unsigned long* indices;

	// Set the number of vertices in the vertex array.
	int vertexCount = 6;

	// Set the number of indices in the index array.
	int indexCount = 6;

	// Create the vertex array.
	vertices = new VertexType_col[vertexCount];
	if (!vertices)
	{
		return false;
	}

	// Create the index array.
	indices = new unsigned long[indexCount];
	if (!indices)
	{
		return false;
	}

	// Load the vertex array with data.

	vertices[0].position = XMFLOAT3(0.0, 0.0, 0.0);
	vertices[1].position = XMFLOAT3(size, 0.0, 0.0);
	vertices[0].color = XMFLOAT4(1.0, 0.0, 0.0, 1.0);
	vertices[1].color = XMFLOAT4(1.0, 0.0, 0.0, 1.0);

	vertices[2].position = XMFLOAT3(0.0, 0.0, 0.0);
	vertices[3].position = XMFLOAT3(0.0, size, 0.0);
	vertices[2].color = XMFLOAT4(0.0, 1.0, 0.0, 1.0);
	vertices[3].color = XMFLOAT4(0.0, 1.0, 0.0, 1.0);

	vertices[4].position = XMFLOAT3(0.0, 0.0, 0.0);
	vertices[5].position = XMFLOAT3(0.0, 0.0, size);
	vertices[4].color = XMFLOAT4(0.0, 0.0, 1.0, 1.0);
	vertices[5].color = XMFLOAT4(0.0, 0.0, 1.0, 1.0);

	indices[0] = 0;
	indices[1] = 1;
	indices[2] = 2;
	indices[3] = 3;
	indices[4] = 4;
	indices[5] = 5;

	return mesh_axes.Update(device, vertices, vertexCount, indices, indexCount);
}

bool Medical_Volume::UpdateRayCastingVertexBuffers(ID3D11Device * device)
{
	VertexType_rc* vertices;
	unsigned long* indices;

	// Set the number of vertices in the vertex array.
	int vertexCount = 6*4;

	// Set the number of indices in the index array.
	int indexCount = 36; //6 per side

	// Create the vertex array.
	vertices = new VertexType_rc[vertexCount];
	if (!vertices)
	{
		return false;
	}

	// Create the index array.
	indices = new unsigned long[indexCount];
	if (!indices)
	{
		return false;
	}

	float mins[] = { 0.5f/(float)(this->t3D->volumedata.width),
		0.5f/(float)(this->t3D->volumedata.height),
		0.5f/(float)(this->t3D->volumedata.depth)};
	float maxes[] = { 1.0 - mins[0],1.0 - mins[1],1.0 - mins[2] };

	XMFLOAT3 positions[8];
	positions[0] = XMFLOAT3(mins[0], maxes[1], mins[2]);
	positions[1] = XMFLOAT3(mins[0], mins[1], mins[2]);
	positions[2] = XMFLOAT3(maxes[0], mins[1], mins[2]);
	positions[3] = XMFLOAT3(maxes[0], maxes[1], mins[2]);
	positions[4] = XMFLOAT3(mins[0], maxes[1], maxes[2]);
	positions[5] = XMFLOAT3(mins[0], mins[1], maxes[2]);
	positions[6] = XMFLOAT3(maxes[0], mins[1], maxes[2]);
	positions[7] = XMFLOAT3(maxes[0], maxes[1], maxes[2]);
	
	for (int n = 0; n <= 7; n++)
	{
		vertices[n].slice_orientation = 2; //Front and back are orthogonal to the z axis
	}

	//Front
	vertices[0].position = positions[0];
	vertices[1].position = positions[1];
	vertices[2].position = positions[2];
	vertices[3].position = positions[3];
	indices[0] = 0;
	indices[1] = 1;
	indices[2] = 3;
	indices[3] = 3;
	indices[4] = 1;
	indices[5] = 2;

	//Back
	vertices[4].position = positions[7];
	vertices[5].position = positions[6];
	vertices[6].position = positions[5];
	vertices[7].position = positions[4];
	indices[6] = 4;
	indices[7] = 5;
	indices[8] = 6;
	indices[9] = 4;
	indices[10] = 6;
	indices[11] = 7;

	for (int n = 8; n <= 15; n++)
	{
		vertices[n].slice_orientation = 0; //Left and right are orthogonal to the x axis
	}

	//Left
	vertices[8].position = positions[4];
	vertices[9].position = positions[5];
	vertices[10].position = positions[1];
	vertices[11].position = positions[0];
	indices[12] = 8;
	indices[13] = 9;
	indices[14] = 10;
	indices[15] = 8;
	indices[16] = 10;
	indices[17] = 11;

	//Right
	vertices[12].position = positions[3];
	vertices[13].position = positions[2];
	vertices[14].position = positions[6];
	vertices[15].position = positions[7];
	indices[18] = 12;
	indices[19] = 13;
	indices[20] = 14;
	indices[21] = 12;
	indices[22] = 14;
	indices[23] = 15;

	for (int n = 16; n <= 23; n++)
	{
		vertices[n].slice_orientation = 1; //Top and bottom are orthogonal to the y axis
	}

	//Top
	vertices[16].position = positions[1];
	vertices[17].position = positions[5];
	vertices[18].position = positions[6];
	vertices[19].position = positions[2];
	indices[24] = 16;
	indices[25] = 17;
	indices[26] = 18;
	indices[27] = 16;
	indices[28] = 18;
	indices[29] = 19;

	//Bottom
	vertices[20].position = positions[4];
	vertices[21].position = positions[0];
	vertices[22].position = positions[3];
	vertices[23].position = positions[7];
	indices[30] = 20;
	indices[31] = 21;
	indices[32] = 22;
	indices[33] = 20;
	indices[34] = 22;
	indices[35] = 23;

	return mesh_raycast.Update(device, vertices, vertexCount, indices, indexCount);
}

bool Medical_Volume::LoadTexture(ID3D11Device* device, std::string filename)
{

	if (t3D)
	{
		t3D->ReleaseResources();
		delete t3D;
	}
	t3D = new Medical_Texture3D(device);
	if (t3D)
	{
		/*
		bool createfromDICOM = false;
		if(createfromDICOM)
		{
		if(!DCMTK_Operations::getdata_DCMTK(filename, &(m_Texture->data)))
		{ TRM_utils::debug("DICOM file loading failed."); return false; }
		m_Texture->data.save_asfile(testfile);
		}
		else
		*/
		if (!t3D->volumedata.load_fromfile(filename))
		{
			TRM_utils::debug("Custom file loading failed.");
			return false;
		}
		float min= FLT_MAX;
		float max=-FLT_MAX;
		for (int n = 0; n < t3D->volumedata.width*t3D->volumedata.height*t3D->volumedata.depth; n++)
		{
			if (t3D->volumedata.data[n] > max)
			{
				max = t3D->volumedata.data[n];
			}
			if (t3D->volumedata.data[n] < min)
			{
				min = t3D->volumedata.data[n];
			}
		}
		t3D->set_minmax(min, max);
		if (!t3D->CreateTexture()) {
			TRM_utils::debug("Texture creation failed.");
			return false;
		}
	}
	else
	{
		TRM_utils::debug("m_Texture not initialized. Returning.");
		return false;
	}

	return true;
}

ID3D11SamplerState * Medical_Volume::GetSamplerState(ID3D11Device * dev)
{
	return sampler;
}

void Medical_Volume::BuildOrientationPairs()
{
	/*
	enum Dir
	{
		X,
		Y,
		Z
	};

	XMFLOAT3 tests[3];
	tests[0] = t3D->volumedata.column_direction;
	tests[1] = t3D->volumedata.row_direction;
	tests[2] = t3D->volumedata.depth_direction;

	XMFLOAT3 positives[3];
	Dir directions[3];

	bool dimfound[3];
	bool testmatched[3];

	for (int n = 0; n < 3; n++)
	{
		TRM_utils::debug("Direction " + TRM_utils::tostring((long long)n) + " is " + DXMathHelper::xmfloat3_tostring(tests[n]));
		XMFLOAT3 test;
		DXMathHelper::xmfloat3_copy(&tests[n], &test);

		float x = abs(test.x);
		float y = abs(test.y);
		float z = abs(test.z);

		if (x > y && x > z)
		{
			if (test.x < 0.0) {
				test = DXMathHelper::xmfloat3_component_multiply(test, -1.0);
			}
			positives[0] = test;
			dimfound[0] = true;
			directions[n] = X;
			testmatched[n] = true;
		}
		else if (y > x && y > z)
		{
			if (test.y < 0.0) {
				test = DXMathHelper::xmfloat3_component_multiply(test, -1.0);
			}
			positives[1] = test;
			dimfound[1] = true;
			directions[n] = Y;
			testmatched[n] = true;
		}
		else
		{
			if (test.z < 0.0) {
				test = DXMathHelper::xmfloat3_component_multiply(test, -1.0);
			}
			positives[2] = test;
			dimfound[2] = true;
			directions[n] = Z;
			testmatched[n] = true;
		}
	}

	for (int n = 0; n < 3; n++)
	{
		if (!dimfound[n])
		{
			for (int m = 0; m < 3; m++)
			{
				if (!testmatched[m])
				{
					testmatched[m] = true;
					dimfound[n] = true;
					positives[n] = tests[m];
					directions[m] = (Dir)n;
					break;
				}
			}
		}
	}

	if (!Texturespace_Modelspace_Handedness_IsOpposite()) { positives[1] = DXMathHelper::xmfloat3_component_multiply(positives[1], -1.0); } //Actually interested in negative y axis, so needs ot be inverted if coordinate system was inverted.

	this->views[Anatomic_Orientation::Axial].forward = positives[2];
	this->views[Anatomic_Orientation::Axial].up = positives[1];

	this->views[Anatomic_Orientation::Coronal].forward = positives[1];
	this->views[Anatomic_Orientation::Coronal].up = positives[2];

	this->views[Anatomic_Orientation::Sagittal].forward = positives[0];
	this->views[Anatomic_Orientation::Sagittal].up = positives[2];
	*/

	XMFLOAT3 positives[3];
	positives[0] = XMFLOAT3(1, 0, 0);
	positives[1] = XMFLOAT3(0, 1, 0);
	positives[2] = XMFLOAT3(0, 0, 1);
	if (model->Texturespace_Modelspace_Handedness_IsOpposite()) { positives[1] = DXMathHelper::xmfloat3_component_multiply(positives[1], -1.0); }

	XMFLOAT3 studypositives[3];
	studypositives[0]=model->Texturespace_to_Modelspace(XMFLOAT3(1, 0, 0));
	studypositives[1] = model->Texturespace_to_Modelspace(XMFLOAT3(0, 1, 0));
	studypositives[2] = model->Texturespace_to_Modelspace(XMFLOAT3(0, 0, 1));
	//DXMathHelper::xmfloat3_copy(&t3D->volumedata.column_direction, &studypositives[0]);
	//DXMathHelper::xmfloat3_copy(&t3D->volumedata.row_direction, &studypositives[1]);
	//DXMathHelper::xmfloat3_copy(&t3D->volumedata.depth_direction, &studypositives[2]);
	if (!model->Texturespace_Modelspace_Handedness_IsOpposite()) {
		positives[1] = DXMathHelper::xmfloat3_component_multiply(positives[1], -1.0);
		studypositives[1] = DXMathHelper::xmfloat3_component_multiply(studypositives[1], -1.0);
	}

	this->views[Anatomic_Orientation::Axial].forward = positives[2];
	this->views[Anatomic_Orientation::Axial].up = positives[1];

	this->views[Anatomic_Orientation::Coronal].forward = DXMathHelper::xmfloat3_component_multiply(positives[1], -1.0);
	this->views[Anatomic_Orientation::Coronal].up = positives[2];

	this->views[Anatomic_Orientation::Sagittal].forward = positives[0];
	this->views[Anatomic_Orientation::Sagittal].up = positives[2];

	this->views[Anatomic_Orientation::Default].forward = studypositives[2];
	this->views[Anatomic_Orientation::Default].up = studypositives[1];

	this->views[Anatomic_Orientation::Bottom].forward = studypositives[1];
	this->views[Anatomic_Orientation::Bottom].up = DXMathHelper::xmfloat3_component_multiply(studypositives[2], -1.0);

	this->views[Anatomic_Orientation::Side].forward = studypositives[0];
	this->views[Anatomic_Orientation::Side].up = studypositives[1];
}

Transform_Transition::View Medical_Volume::GetOrientationView(Anatomic_Orientation orientation)
{
	if (orientation > numberofviews)
	{
		Transform_Transition::View blank;
		TRM_utils::debug("Illegal orientation view request");
		return blank;
	}
	else
	{
		return views[orientation];
	}
}



