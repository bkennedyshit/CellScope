#include "stdafx.h"
#include "System.h"
#include "Emu/IPC_config.h"
#include "IPC_socket.h"
#include "rpcs3_version.h"


namespace IPC_socket
{
	const u8& IPC_impl::read8(u32 addr)
	{
		return vm::read8(addr);
	}

	void IPC_impl::write8(u32 addr, u8 value)
	{
		vm::write8(addr, value);
	}

	const be_t<u16>& IPC_impl::read16(u32 addr)
	{
		return vm::read16(addr);
	}

	void IPC_impl::write16(u32 addr, be_t<u16> value)
	{
		vm::write16(addr, value);
	}

	const be_t<u32>& IPC_impl::read32(u32 addr)
	{
		return vm::read32(addr);
	}

	void IPC_impl::write32(u32 addr, be_t<u32> value)
	{
		vm::write32(addr, value);
	}

	const be_t<u64>& IPC_impl::read64(u32 addr)
	{
		return vm::read64(addr);
	}

	void IPC_impl::write64(u32 addr, be_t<u64> value)
	{
		vm::write64(addr, value);
	}

	int IPC_impl::get_port()
	{
		return g_cfg_ipc.get_port();
	}

	pine::EmuStatus IPC_impl::get_status()
	{
		switch (Emu.GetStatus())
		{
		case system_state::running:
			return pine::EmuStatus::Running;
		case system_state::paused:
			return pine::EmuStatus::Paused;
		default:
			return pine::EmuStatus::Shutdown;
		}
	}

	const std::string& IPC_impl::get_title()
	{
		return Emu.GetTitle();
	}

	const std::string& IPC_impl::get_title_ID()
	{
		return Emu.GetTitleID();
	}

	const std::string& IPC_impl::get_executable_hash()
	{
		return Emu.GetExecutableHash();
	}

	const std::string& IPC_impl::get_app_version()
	{
		return Emu.GetAppVersion();
	}

	std::string IPC_impl::get_version_and_branch()
	{
		return rpcs3::get_version_and_branch();
	}

	IPC_impl& IPC_impl::operator=(thread_state)
	{
		return *this;
	}

#ifdef RPCS3_FORK_PROBE_01
	bool IPC_impl::handle_v2_command(u8 v2_cmd, char* payload, usz payload_size, usz& consumed, char* out_buf, usz out_capacity, usz& replied)
	{
		// Commands:
		// 1: V2_Negotiate
		// 2: V2_TogglePause
		// 3: V2_SubscribeEvent
		// 4: V2_PollEvents
		consumed = 0;
		replied = 0;

		switch(v2_cmd)
		{
		case 1: // V2_Negotiate
			if (out_capacity < 4) return false;
			out_buf[0] = 0; // version MSB
			out_buf[1] = 1; // version LSB
			out_buf[2] = 0; // Caps
			out_buf[3] = 0; // Caps
			replied = 4;
			return true;

		case 2: // V2_TogglePause
			if (Emu.IsRunning() && Emu.GetStatus(false) == system_state::running)
				Emu.Pause();
			else if (Emu.GetStatus(false) == system_state::paused)
				Emu.Resume();

			// Acknowledge
			if (out_capacity < 1) return false;
			out_buf[0] = 1;
			replied = 1;
			return true;

		case 3: // V2_SubscribeEvent
			// For the probe, we just acknowledge the subscription
			if (payload_size < 1) return false;
			consumed = 1; // event type
			if (out_capacity < 1) return false;
			out_buf[0] = 1; // Success
			replied = 1;
			return true;

		case 4: // V2_PollEvents
			// Send a dummy syscall trace event
			{
				const char* dummy_evt = "{\"event\": \"syscall\", \"id\": 1, \"args\": [0,0,0], \"ret\": 0}";
				size_t len = strlen(dummy_evt);
				if (out_capacity < len + 3) return false;

				// Output format: Status(u8), length(u16), data
				out_buf[0] = 0; // Success
				out_buf[1] = (len >> 8) & 0xFF;
				out_buf[2] = len & 0xFF;
				memcpy(out_buf + 3, dummy_evt, len);
				replied = len + 3;
				return true;
			}

		default:
			return false;
		}
	}
#endif

	IPC_server_manager::IPC_server_manager(bool enabled)
	{
		// Enable IPC if needed
		set_server_enabled(enabled);
	}

	void IPC_server_manager::set_server_enabled(bool enabled)
	{
		if (enabled)
		{
			int port = g_cfg_ipc.get_port();
			if (!m_ipc_server || port != m_old_port)
			{
				IPC.notice("Starting server with port %d", port);
				m_ipc_server = std::make_unique<IPC_server>();
				m_old_port = port;
			}
		}
		else if (m_ipc_server)
		{
			IPC.notice("Stopping server");
			m_ipc_server.reset();
		}
	}
}
