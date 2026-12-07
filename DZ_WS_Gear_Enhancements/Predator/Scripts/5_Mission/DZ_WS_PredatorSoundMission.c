modded class MissionServer
{
	protected ref DZ_WS_PredatorSounds m_DZ_WS_PredatorSounds;

	override void OnInit()
	{
		super.OnInit();
		m_DZ_WS_PredatorSounds = new DZ_WS_PredatorSounds;
		GetRPCManager().AddRPC(DZ_WS_PredatorSounds.RPC_NAMESPACE, "Request", m_DZ_WS_PredatorSounds);
	}

	override void OnMissionFinish()
	{
		GetRPCManager().RemoveRPC(DZ_WS_PredatorSounds.RPC_NAMESPACE, "Request");
		super.OnMissionFinish();
	}
}

modded class MissionGameplay
{
	protected ref DZ_WS_PredatorSounds m_DZ_WS_PredatorSounds;
	protected UAInput m_DZ_WS_PredatorInput1;
	protected UAInput m_DZ_WS_PredatorInput2;
	protected UAInput m_DZ_WS_PredatorInput3;

	override void OnInit()
	{
		super.OnInit();
		m_DZ_WS_PredatorSounds = new DZ_WS_PredatorSounds;
		GetRPCManager().AddRPC(DZ_WS_PredatorSounds.RPC_NAMESPACE, "Play", m_DZ_WS_PredatorSounds, SingleplayerExecutionType.Client);
		m_DZ_WS_PredatorInput1 = GetUApi().GetInputByName("UADZ_WS_PredatorSound1");
		m_DZ_WS_PredatorInput2 = GetUApi().GetInputByName("UADZ_WS_PredatorSound2");
		m_DZ_WS_PredatorInput3 = GetUApi().GetInputByName("UADZ_WS_PredatorSound3");
		if (!m_DZ_WS_PredatorInput1 || !m_DZ_WS_PredatorInput2 || !m_DZ_WS_PredatorInput3)
			Error("[DZ_WS] Predator sound inputs could not be loaded");
	}

	override void OnMissionFinish()
	{
		GetRPCManager().RemoveRPC(DZ_WS_PredatorSounds.RPC_NAMESPACE, "Play");
		super.OnMissionFinish();
	}

	override void OnUpdate(float timeslice)
	{
		super.OnUpdate(timeslice);
		if (GetUIManager().GetMenu() || !m_DZ_WS_PredatorInput1 || !m_DZ_WS_PredatorInput2 || !m_DZ_WS_PredatorInput3)
			return;

		PlayerBase player = PlayerBase.Cast(GetGame().GetPlayer());
		if (!player || !player.IsAlive() || player.IsUnconscious() || !DZ_WS_PredatorProtection.HasCompleteSet(player))
			return;

		if (m_DZ_WS_PredatorInput1.LocalPress())
			DZ_WS_RequestPredatorSound(player, 0);
		else if (m_DZ_WS_PredatorInput2.LocalPress())
			DZ_WS_RequestPredatorSound(player, 1);
		else if (m_DZ_WS_PredatorInput3.LocalPress())
			DZ_WS_RequestPredatorSound(player, 2);
	}

	void DZ_WS_RequestPredatorSound(PlayerBase player, int sound)
	{
		GetRPCManager().SendRPC(DZ_WS_PredatorSounds.RPC_NAMESPACE, "Request", new Param1<int>(sound), true, null, player);
	}
}
