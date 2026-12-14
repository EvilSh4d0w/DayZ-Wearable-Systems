modded class MissionServer
{
	protected ref DZ_WS_PredatorCloak m_DZ_WS_PredatorCloak;

	override void OnInit()
	{
		super.OnInit();
		m_DZ_WS_PredatorCloak = new DZ_WS_PredatorCloak;
		GetRPCManager().AddRPC(DZ_WS_PredatorCloak.RPC_NAMESPACE, "SetActive", m_DZ_WS_PredatorCloak);
	}

	override void OnMissionFinish()
	{
		GetRPCManager().RemoveRPC(DZ_WS_PredatorCloak.RPC_NAMESPACE, "SetActive");
		super.OnMissionFinish();
	}
}

modded class MissionGameplay
{
	protected UAInput m_DZ_WS_PredatorCloakInput;
	protected ref DZ_WS_PredatorCloakVisuals m_DZ_WS_PredatorCloakVisuals;

	override void OnInit()
	{
		super.OnInit();
		m_DZ_WS_PredatorCloakInput = GetUApi().GetInputByName("UADZ_WS_PredatorCloak");
		m_DZ_WS_PredatorCloakVisuals = new DZ_WS_PredatorCloakVisuals;
		if (!m_DZ_WS_PredatorCloakInput)
			Error("[DZ_WS_Predator] Cloak input could not be loaded");
	}

	override void OnUpdate(float timeslice)
	{
		super.OnUpdate(timeslice);
		PlayerBase player = PlayerBase.Cast(GetGame().GetPlayer());
		m_DZ_WS_PredatorCloakVisuals.Update(player, timeslice);
		if (!player || !m_DZ_WS_PredatorCloakInput || GetUIManager().GetMenu())
			return;
		if (m_DZ_WS_PredatorCloakInput.LocalPress())
			GetRPCManager().SendRPC(DZ_WS_PredatorCloak.RPC_NAMESPACE, "SetActive", new Param1<bool>(!player.DZ_WS_IsCloaked()), true, null, player);
	}

	override void OnMissionFinish()
	{
		if (m_DZ_WS_PredatorCloakVisuals)
			m_DZ_WS_PredatorCloakVisuals.Clear();
		super.OnMissionFinish();
	}
}
