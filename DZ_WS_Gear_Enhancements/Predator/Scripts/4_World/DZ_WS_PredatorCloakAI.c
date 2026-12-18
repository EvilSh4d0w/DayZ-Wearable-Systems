class DZ_WS_PredatorCloakAI
{
	static const bool EXPERIMENTAL_INFECTED_VISION = true;
	static const bool EXPERIMENTAL_VISION_DIAGNOSTIC = true;
	static const float FULL_BONUS_DISTANCE = 15.0;
	static const float FULL_BONUS_FACTOR = 0.5;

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
		if (!DZ_WS_PredatorCloakAI.EXPERIMENTAL_INFECTED_VISION || !GetGame().IsServer() || !m_DZ_WS_CloakPlayer || !m_DZ_WS_CloakPlayer.DZ_WS_IsCloaked())
			return baseline;

		bool report = DZ_WS_PredatorCloakAI.EXPERIMENTAL_VISION_DIAGNOSTIC && GetGame().GetTime() >= m_DZ_WS_NextVisionDiagnostic;
		if (report)
			m_DZ_WS_NextVisionDiagnostic = GetGame().GetTime() + 5000;
		if (!DayZInfected.Cast(pApplicant))
		{
			if (report)
				Print("[DZ_WS_Predator] Cloak vision callback: applicant is not an infected");
			return baseline;
		}

		HumanMovementState state = new HumanMovementState;
		m_DZ_WS_CloakPlayer.GetMovementState(state);
		float distance = vector.Distance(m_DZ_WS_CloakPlayer.GetPosition(), pApplicant.GetPosition());
		float factor = DZ_WS_PredatorCloakAI.GetVisionFactor(distance, state);
		if (report)
			Print(string.Format("[DZ_WS_Predator] Cloak vision callback: distance=%1m baseline=%2 factor=%3", distance, baseline, factor));
		return baseline * factor;
	}
}
