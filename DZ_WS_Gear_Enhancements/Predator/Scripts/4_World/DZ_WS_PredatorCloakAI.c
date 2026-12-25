class DZ_WS_PredatorCloakAI
{
	static const bool EXPERIMENTAL_INFECTED_VISION = true;
	static const bool EXPERIMENTAL_VISION_DIAGNOSTIC = true;
	static const bool EXPERIMENTAL_AI_TRANSITION_DIAGNOSTIC = true;
	static const bool EXPERIMENTAL_PLAYER_NOISE_DIAGNOSTIC = true;
	static const float FULL_BONUS_DISTANCE = 15.0;
	static const float FULL_BONUS_FACTOR = 0.5;
	static const float DIAGNOSTIC_RANGE = 60.0;
	protected static int s_NextPlayerDiagnosticId;
	protected static int s_NextInfectedDiagnosticId;

	static int NextPlayerDiagnosticId()
	{
		s_NextPlayerDiagnosticId++;
		return s_NextPlayerDiagnosticId;
	}

	static int NextInfectedDiagnosticId()
	{
		s_NextInfectedDiagnosticId++;
		return s_NextInfectedDiagnosticId;
	}

	static float GetVisionFactor(float distance, HumanMovementState state)
	{
		float nearDistance = 5.0;
		int movement = AITargetCallbacksPlayer.StanceToMovementIdxTranslation(state);
		if (movement == DayZPlayerConstants.MOVEMENTIDX_IDLE)
			nearDistance = 0.5;
		else if (movement == DayZPlayerConstants.MOVEMENTIDX_RUN || movement == DayZPlayerConstants.MOVEMENTIDX_SPRINT || movement == DayZPlayerConstants.MOVEMENTIDX_CROUCH_RUN)
			nearDistance = 10.0;
		else if (state.m_iStanceIdx == DayZPlayerConstants.STANCEIDX_CROUCH || state.m_iStanceIdx == DayZPlayerConstants.STANCEIDX_RAISEDCROUCH || state.IsInProne() || state.IsInRaisedProne())
			nearDistance = 2.0;

		float bonus = Math.Clamp((distance - nearDistance) / (FULL_BONUS_DISTANCE - nearDistance), 0.0, 1.0);
		return 1.0 - bonus * (1.0 - FULL_BONUS_FACTOR);
	}
}

modded class PlayerBase
{
	protected int m_DZ_WS_AIDiagnosticId;
	protected int m_DZ_WS_NextNoiseDiagnostic;
	protected int m_DZ_WS_SuppressedNoiseDiagnostics;

	int DZ_WS_GetAIDiagnosticId()
	{
		if (!m_DZ_WS_AIDiagnosticId)
			m_DZ_WS_AIDiagnosticId = DZ_WS_PredatorCloakAI.NextPlayerDiagnosticId();
		return m_DZ_WS_AIDiagnosticId;
	}

	override void AddNoise(NoiseParams noisePar, float noiseMultiplier = 1.0)
	{
		super.AddNoise(noisePar, noiseMultiplier);
		if (!DZ_WS_PredatorCloakAI.EXPERIMENTAL_PLAYER_NOISE_DIAGNOSTIC || !GetGame().IsServer() || !noisePar || !GetInventory() || !DZ_WS_PredatorProtection.HasCompleteSet(this))
			return;

		int now = GetGame().GetTime();
		if (now < m_DZ_WS_NextNoiseDiagnostic)
		{
			m_DZ_WS_SuppressedNoiseDiagnostics++;
			return;
		}
		m_DZ_WS_NextNoiseDiagnostic = now + 1000;
		Print(string.Format("[DZ_WS_Predator] AI noise source: timeMs=%1 player=%2 cloaked=%3 multiplier=%4 suppressedSinceLast=%5", now, DZ_WS_GetAIDiagnosticId(), DZ_WS_IsCloaked(), noiseMultiplier, m_DZ_WS_SuppressedNoiseDiagnostics));
		m_DZ_WS_SuppressedNoiseDiagnostics = 0;
	}
}

modded class ZombieBase
{
	protected int m_DZ_WS_AIDiagnosticId;
	protected int m_DZ_WS_NextTransitionDiagnostic;
	protected int m_DZ_WS_LastDiagnosticMind;
	protected EntityAI m_DZ_WS_LastDiagnosticTarget;
	protected bool m_DZ_WS_HasDiagnosticSnapshot;

	int DZ_WS_GetAIDiagnosticId()
	{
		if (!m_DZ_WS_AIDiagnosticId)
			m_DZ_WS_AIDiagnosticId = DZ_WS_PredatorCloakAI.NextInfectedDiagnosticId();
		return m_DZ_WS_AIDiagnosticId;
	}

	override void CommandHandler(float pDt, int pCurrentCommandID, bool pCurrentCommandFinished)
	{
		super.CommandHandler(pDt, pCurrentCommandID, pCurrentCommandFinished);
		if (!DZ_WS_PredatorCloakAI.EXPERIMENTAL_AI_TRANSITION_DIAGNOSTIC || !GetGame().IsServer() || !IsAlive())
			return;

		int now = GetGame().GetTime();
		if (now < m_DZ_WS_NextTransitionDiagnostic)
			return;
		m_DZ_WS_NextTransitionDiagnostic = now + 500;
		DayZInfectedInputController controller = GetInputController();
		if (!controller)
			return;

		int mind = controller.GetMindState();
		EntityAI target = controller.GetTargetEntity();
		bool initial = !m_DZ_WS_HasDiagnosticSnapshot;
		if (initial || mind != m_DZ_WS_LastDiagnosticMind || target != m_DZ_WS_LastDiagnosticTarget)
			DZ_WS_ReportAITransition(now, pCurrentCommandID, mind, target, initial);
		m_DZ_WS_LastDiagnosticMind = mind;
		m_DZ_WS_LastDiagnosticTarget = target;
		m_DZ_WS_HasDiagnosticSnapshot = true;
	}

	protected void DZ_WS_ReportAITransition(int now, int command, int mind, EntityAI target, bool initial)
	{
		array<Man> players = new array<Man>;
		GetGame().GetPlayers(players);
		foreach (Man man: players)
		{
			PlayerBase player = PlayerBase.Cast(man);
			if (!player || !player.IsAlive() || vector.Distance(GetPosition(), player.GetPosition()) > DZ_WS_PredatorCloakAI.DIAGNOSTIC_RANGE || !player.GetInventory() || !DZ_WS_PredatorProtection.HasCompleteSet(player))
				continue;
			DZ_WS_ReportAIObservation(player, now, command, mind, target, initial);
		}
	}

	protected void DZ_WS_ReportAIObservation(PlayerBase player, int now, int command, int mind, EntityAI target, bool initial)
	{
		string targetState = "none";
		if (target == player)
			targetState = "player";
		else if (target)
			targetState = "other";
		string previousTargetState = "none";
		if (m_DZ_WS_LastDiagnosticTarget == player)
			previousTargetState = "player";
		else if (m_DZ_WS_LastDiagnosticTarget)
			previousTargetState = "other";
		HumanMovementState movement = new HumanMovementState;
		player.GetMovementState(movement);
		string context = string.Format(" distance=%1m cloaked=%2 stance=%3 movement=%4 command=%5", vector.Distance(GetPosition(), player.GetPosition()), player.DZ_WS_IsCloaked(), movement.m_iStanceIdx, movement.m_iMovement, command);
		string transition = string.Format(" initial=%1 mindBefore=%2 mindNow=%3 targetBefore=%4 targetNow=%5", initial, m_DZ_WS_LastDiagnosticMind, mind, previousTargetState, targetState);
		Print(string.Format("[DZ_WS_Predator] AI observation: timeMs=%1 infected=%2 class=%3 player=%4", now, DZ_WS_GetAIDiagnosticId(), GetType(), player.DZ_WS_GetAIDiagnosticId()) + context + transition);
	}
}

modded class AITargetCallbacksPlayer
{
	protected PlayerBase m_DZ_WS_CloakPlayer;
	protected int m_DZ_WS_NextVisionDiagnostic;

	void AITargetCallbacksPlayer(PlayerBase pPlayer)
	{
		m_DZ_WS_CloakPlayer = pPlayer;
	}

	override float GetMaxVisionRangeModifier(EntityAI pApplicant)
	{
		float baseline = super.GetMaxVisionRangeModifier(pApplicant);
		if (!GetGame().IsServer() || !m_DZ_WS_CloakPlayer)
			return baseline;

		bool cloaked = m_DZ_WS_CloakPlayer.DZ_WS_IsCloaked();
		bool applyFactor = DZ_WS_PredatorCloakAI.EXPERIMENTAL_INFECTED_VISION && cloaked;
		bool report = DZ_WS_PredatorCloakAI.EXPERIMENTAL_VISION_DIAGNOSTIC && GetGame().GetTime() >= m_DZ_WS_NextVisionDiagnostic;
		if (report)
		{
			m_DZ_WS_NextVisionDiagnostic = GetGame().GetTime() + 5000;
			if (!cloaked && !DZ_WS_PredatorProtection.HasCompleteSet(m_DZ_WS_CloakPlayer))
				report = false;
		}
		if (!applyFactor && !report)
			return baseline;

		DayZInfected infected = DayZInfected.Cast(pApplicant);
		if (!infected)
		{
			if (report && cloaked)
			{
				if (pApplicant)
					Print(string.Format("[DZ_WS_Predator] Cloak vision callback: applicant=%1 is not an infected", pApplicant.GetType()));
				else
					Print("[DZ_WS_Predator] Cloak vision callback: applicant is null");
			}
			return baseline;
		}

		HumanMovementState state = new HumanMovementState;
		m_DZ_WS_CloakPlayer.GetMovementState(state);
		float distance = vector.Distance(m_DZ_WS_CloakPlayer.GetPosition(), infected.GetPosition());
		float factor = 1.0;
		if (applyFactor)
			factor = DZ_WS_PredatorCloakAI.GetVisionFactor(distance, state);
		if (report)
		{
			int mindState = -1;
			string targetState = "controller_unavailable";
			DayZInfectedInputController controller = infected.GetInputController();
			if (controller)
			{
				mindState = controller.GetMindState();
				EntityAI target = controller.GetTargetEntity();
				targetState = "none";
				if (target == m_DZ_WS_CloakPlayer)
					targetState = "player";
				else if (target)
					targetState = "other";
			}
			int infectedId;
			ZombieBase zombie = ZombieBase.Cast(infected);
			if (zombie)
				infectedId = zombie.DZ_WS_GetAIDiagnosticId();
			string details = string.Format(" mind=%1 target=%2 timeMs=%3 infected=%4 player=%5", mindState, targetState, GetGame().GetTime(), infectedId, m_DZ_WS_CloakPlayer.DZ_WS_GetAIDiagnosticId());
			Print(string.Format("[DZ_WS_Predator] Cloak vision callback: applicant=%1 distance=%2m cloaked=%3 stance=%4 movement=%5 baseline=%6 factor=%7 result=%8", infected.GetType(), distance, cloaked, state.m_iStanceIdx, state.m_iMovement, baseline, factor, baseline * factor) + details);
		}
		if (applyFactor)
			return baseline * factor;
		return baseline;
	}
}
