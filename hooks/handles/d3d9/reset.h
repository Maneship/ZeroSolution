HRESULT APIENTRY hooks::handles::reset(IDirect3DDevice9* device, D3DPRESENT_PARAMETERS* presentation_parameters)
{
	menu::release_device_objects();
	render_manager::release_device_objects();
	ImGui_ImplDX9_InvalidateDeviceObjects();

	HRESULT result = originals::reset(device, presentation_parameters);

	if (SUCCEEDED(result)) ImGui_ImplDX9_CreateDeviceObjects();

	return result;
}
