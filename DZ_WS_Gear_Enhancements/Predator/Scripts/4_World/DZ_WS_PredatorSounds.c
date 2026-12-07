class DZ_WS_PredatorSounds
{
	static const string RPC_NAMESPACE = "DZ_WS_PredatorSounds";
	static const int COOLDOWN_MS = 2000;

	static float GetVoiceRange(int level)
	{
		switch (level)
		{
			case VoiceLevelWhisper: return 8;
			case VoiceLevelTalk: return 30;
			case VoiceLevelShout: return 50;
		}
		return 0;
	}

	static string GetSoundSet(int sound, int level)
	{
		string name;
		switch (sound)
		{
			case 0: name = "DZ_WS_Predator_EffectFree_"; break;
			case 1: name = "DZ_WS_Predator_Effect_"; break;
			case 2: name = "DZ_WS_Predator_Roar_"; break;
			default: return "";
		}
		switch (level)
		{
			case VoiceLevelWhisper: return name + "Whisper_SoundSet";
			case VoiceLevelTalk: return name + "Talk_SoundSet";
			case VoiceLevelShout: return name + "Shout_SoundSet";
		}
		return "";
	}

	void Request(CallType type, ParamsReadContext ctx, PlayerIdentity sender, Object target)
	{
		if (type != CallType.Server || !sender)
			return;

		Param1<int> data;
		PlayerBase player = PlayerBase.Cast(target);
		if (!ctx.Read(data) || !player || !player.GetIdentity() || player.GetIdentity().GetId() != sender.GetId())
		{
			Error("[DZ_WS] Invalid Predator sound request");
			return;
		}
		if (data.param1 < 0 || data.param1 > 2)
		{
			Error("[DZ_WS] Invalid Predator sound index");
			return;
		}
		int now = GetGame().GetTime();
		int level = GetGame().GetVoiceLevel(player);
		float range = GetVoiceRange(level);
		if (range <= 0)
		{
			Error("[DZ_WS] Invalid Predator voice level");
			return;
		}

		if (!player.DZ_WS_TryBeginPredatorSound(now))
			return;

		array<Man> players = new array<Man>;
		GetGame().GetPlayers(players);
		foreach (Man other: players)
		{
			PlayerBase listener = PlayerBase.Cast(other);
			if (listener && listener.GetIdentity() && vector.Distance(player.GetPosition(), listener.GetPosition()) <= range)
				GetRPCManager().SendRPC(RPC_NAMESPACE, "Play", new Param2<int, int>(data.param1, level), true, listener.GetIdentity(), player);
		}
	}

	void Play(CallType type, ParamsReadContext ctx, PlayerIdentity sender, Object target)
	{
		if (type != CallType.Client)
			return;

		Param2<int, int> data;
		if (!ctx.Read(data) || !target)
		{
			Error("[DZ_WS] Invalid Predator sound playback");
			return;
		}
		string soundSet = GetSoundSet(data.param1, data.param2);
		if (soundSet == "")
		{
			Error("[DZ_WS] Invalid Predator sound playback selection");
			return;
		}
		EffectSound sound = SEffectManager.PlaySoundOnObject(soundSet, target);
		if (!sound)
		{
			Error("[DZ_WS] Failed to play Predator sound " + soundSet);
			return;
		}
		sound.SetAutodestroy(true);
	}
}

modded class PlayerBase
{
	protected int m_DZ_WS_NextPredatorSoundTime;

	bool DZ_WS_TryBeginPredatorSound(int now)
	{
		if (!IsAlive() || IsUnconscious() || !DZ_WS_PredatorProtection.HasCompleteSet(this) || now < m_DZ_WS_NextPredatorSoundTime)
			return false;

		m_DZ_WS_NextPredatorSoundTime = now + DZ_WS_PredatorSounds.COOLDOWN_MS;
		return true;
	}
}
