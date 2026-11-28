void __fastcall hooks::handles::create_move(c_hl_client* client, int sequence_number, float input_sample_frametime, bool active)
{
	originals::create_move(client, sequence_number, input_sample_frametime, active);

	c_user_cmd* cmd = interfaces::input->get_user_cmd(sequence_number);
	c_verified_user_cmd* verified_cmd = interfaces::input->get_verified_user_cmd(sequence_number);

	if (!cmd || !verified_cmd || !cmd->command_number)
		return;

	globals::last_cmd = *cmd;

	//miscellaneous::fullbright();

	movement::run(cmd);

	freecam::handle(cmd);
	if (freecam::is_active())
	{
		fakelags::apply(true);
		verified_cmd->set_user_cmd(cmd);
		return;
	}

	c_user_cmd old_cmd = *cmd;
    if (settings::aimbot::globals::enable)
    {
        engine_prediction::start(cmd);
        aimbot::run(cmd);
        engine_prediction::end(cmd);
    }
    else
        aimbot::target = {};
	predict_spread::run(cmd);

	bool send_packet = fakelags::run(cmd);
	antiaim::run(cmd, send_packet);
	animfix::run(cmd, send_packet);
	fakelags::apply(send_packet);

	movement::fix(cmd, old_cmd);

	verified_cmd->set_user_cmd(cmd);


}
