modded class MissionServer
{
	protected ref DZ_WS_PredatorVision m_DZ_WS_PredatorVision;

	override void OnInit()
	{
		super.OnInit();
		m_DZ_WS_PredatorVision = new DZ_WS_PredatorVision;
		GetRPCManager().AddRPC(DZ_WS_PredatorVision.RPC_NAMESPACE, "SetMode", m_DZ_WS_PredatorVision);
	}

	override void OnMissionFinish()
	{
		DZ_WS_PredatorTrailStore.Clear();
		GetRPCManager().RemoveRPC(DZ_WS_PredatorVision.RPC_NAMESPACE, "SetMode");
		super.OnMissionFinish();
	}
}

modded class MissionGameplay
{
	protected UAInput m_DZ_WS_PredatorNightInput;
	protected UAInput m_DZ_WS_PredatorNextInput;
	protected UAInput m_DZ_WS_PredatorPreviousInput;
	protected DZ_WS_PredatorThermalPPE m_DZ_WS_ThermalEffect;
	protected ref DZ_WS_PredatorTargets m_DZ_WS_Targets;
	protected ref DZ_WS_PredatorTrailDisplay m_DZ_WS_Trails;
	protected ref DZ_WS_PredatorHud m_DZ_WS_PredatorHud;
	protected bool m_DZ_WS_NightDisableRequested;
	protected int m_DZ_WS_LastVisionMode = DZ_WS_PredatorVisionMode.NIGHT;
	protected PlayerBase m_DZ_WS_NightPlayer;

	override void OnInit()
	{
		super.OnInit();
		m_DZ_WS_PredatorNightInput = GetUApi().GetInputByName("UADZ_WS_PredatorNightVision");
		m_DZ_WS_PredatorNextInput = GetUApi().GetInputByName("UADZ_WS_PredatorVisionNext");
		m_DZ_WS_PredatorPreviousInput = GetUApi().GetInputByName("UADZ_WS_PredatorVisionPrevious");
		m_DZ_WS_ThermalEffect = DZ_WS_PredatorThermalPPE.Cast(PPERequesterBank.GetRequester(DZ_WS_PredatorThermalPPE));
		m_DZ_WS_Targets = new DZ_WS_PredatorTargets;
		m_DZ_WS_Trails = new DZ_WS_PredatorTrailDisplay;
		GetRPCManager().AddRPC(DZ_WS_PredatorVision.RPC_NAMESPACE, "Trail", m_DZ_WS_Trails, SingleplayerExecutionType.Client);
		m_DZ_WS_PredatorHud = new DZ_WS_PredatorHud;
		GetRPCManager().AddRPC(DZ_WS_PredatorVision.RPC_NAMESPACE, "Telemetry", m_DZ_WS_PredatorHud, SingleplayerExecutionType.Client);
		if (!m_DZ_WS_PredatorNightInput || !m_DZ_WS_PredatorNextInput || !m_DZ_WS_PredatorPreviousInput)
			Error("[DZ_WS_Predator] Vision inputs could not be loaded");
		if (!m_DZ_WS_ThermalEffect)
			Error("[DZ_WS_Predator] Thermal PPE requester is unavailable");
	}

	override void OnMissionFinish()
	{
		GetRPCManager().RemoveRPC(DZ_WS_PredatorVision.RPC_NAMESPACE, "Telemetry");
		GetRPCManager().RemoveRPC(DZ_WS_PredatorVision.RPC_NAMESPACE, "Trail");
		if (m_DZ_WS_Targets)
			m_DZ_WS_Targets.Clear();
		if (m_DZ_WS_Trails)
			m_DZ_WS_Trails.Destroy();
		DZ_WS_StopThermalEffect();
		if (m_DZ_WS_PredatorHud)
			m_DZ_WS_PredatorHud.Destroy();
		DZ_WS_StopNightVisionEffect();
		super.OnMissionFinish();
	}

	override void OnUpdate(float timeslice)
	{
		super.OnUpdate(timeslice);

		PlayerBase player = PlayerBase.Cast(GetGame().GetPlayer());
		if (m_DZ_WS_NightPlayer && m_DZ_WS_NightPlayer != player)
			DZ_WS_StopNightVisionEffect();
		if (!player)
		{
			if (m_DZ_WS_PredatorHud)
				m_DZ_WS_PredatorHud.Update(false, DZ_WS_PredatorVisionMode.OFF);
			if (m_DZ_WS_Targets)
				m_DZ_WS_Targets.Clear();
			if (m_DZ_WS_Trails)
				m_DZ_WS_Trails.Update(null, DZ_WS_PredatorVisionMode.OFF, null, false);
			DZ_WS_StopThermalEffect();
			DZ_WS_StopNightVisionEffect();
			return;
		}

		int mode = player.DZ_WS_GetVisionMode();
		bool active = mode != DZ_WS_PredatorVisionMode.OFF;
		if (active)
			m_DZ_WS_LastVisionMode = mode;
		if (!active)
			m_DZ_WS_NightDisableRequested = false;

		bool missingEffect = (mode == DZ_WS_PredatorVisionMode.THERMAL || mode == DZ_WS_PredatorVisionMode.TRAIL) && !m_DZ_WS_ThermalEffect;
		bool externalNightVision = player.DZ_WS_HasExternalNightVision();
		if (active && (externalNightVision || missingEffect) && !m_DZ_WS_NightDisableRequested)
		{
			DZ_WS_RequestVisionMode(player, DZ_WS_PredatorVisionMode.OFF);
			m_DZ_WS_NightDisableRequested = true;
		}

		bool showVision = active && player.IsAlive() && !player.IsUnconscious() && !externalNightVision && !missingEffect && DZ_WS_PredatorProtection.HasCompleteSet(player);
		if (m_DZ_WS_PredatorHud)
			m_DZ_WS_PredatorHud.Update(player.DZ_WS_IsHudPowered() && player.IsAlive() && !player.IsUnconscious() && !GetUIManager().GetMenu(), mode);
		if (showVision && mode == DZ_WS_PredatorVisionMode.NIGHT)
		{
			player.DZ_WS_SetIntegratedNightVision(true);
			m_DZ_WS_NightPlayer = player;
		}
		else
			DZ_WS_StopNightVisionEffect();
		if (showVision && (mode == DZ_WS_PredatorVisionMode.THERMAL || mode == DZ_WS_PredatorVisionMode.TRAIL) && m_DZ_WS_ThermalEffect)
		{
			if (!m_DZ_WS_ThermalEffect.IsRequesterRunning())
				m_DZ_WS_ThermalEffect.Start();
		}
		else
			DZ_WS_StopThermalEffect();
		if (m_DZ_WS_Targets)
		{
			if (showVision)
				m_DZ_WS_Targets.Update(player, mode, timeslice);
			else
				m_DZ_WS_Targets.Clear();
		}
		if (m_DZ_WS_Trails)
			m_DZ_WS_Trails.Update(player, mode, m_DZ_WS_Targets, showVision && !GetUIManager().GetMenu());

		if (!m_DZ_WS_PredatorNightInput || !m_DZ_WS_PredatorNextInput || !m_DZ_WS_PredatorPreviousInput || GetUIManager().GetMenu())
			return;

		if (m_DZ_WS_PredatorNightInput.LocalPress())
		{
			if (active)
				DZ_WS_RequestVisionMode(player, DZ_WS_PredatorVisionMode.OFF);
			else if (player.IsAlive() && !player.IsUnconscious() && !externalNightVision && DZ_WS_PredatorProtection.HasCompleteSet(player))
				DZ_WS_RequestVisionMode(player, m_DZ_WS_LastVisionMode);
		}
	}

	protected void DZ_WS_RequestVisionMode(PlayerBase player, int mode)
	{
		GetRPCManager().SendRPC(DZ_WS_PredatorVision.RPC_NAMESPACE, "SetMode", new Param1<int>(mode), true, null, player);
	}

	protected void DZ_WS_StopNightVisionEffect()
	{
		if (m_DZ_WS_NightPlayer)
			m_DZ_WS_NightPlayer.DZ_WS_SetIntegratedNightVision(false);
		m_DZ_WS_NightPlayer = null;
	}

	protected void DZ_WS_StopThermalEffect()
	{
		if (m_DZ_WS_ThermalEffect && m_DZ_WS_ThermalEffect.IsRequesterRunning())
			m_DZ_WS_ThermalEffect.Stop();
	}
}
