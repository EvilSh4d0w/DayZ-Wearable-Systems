class DZ_WS_PredatorNightVisionState
{
	static bool m_Active;

	static void SetActive(bool active)
	{
		if (m_Active == active)
			return;

		m_Active = active;
		PPERequester_CameraNV requester = PPERequester_CameraNV.Cast(PPERequesterBank.GetRequester(PPERequesterBank.REQ_CAMERANV));
		if (requester && requester.IsRequesterRunning())
			requester.DZ_WS_RefreshNightVisionColor();
	}
}

modded class PPERequester_CameraNV
{
	void DZ_WS_RefreshNightVisionColor()
	{
		SetNVMode(m_CurrentMode);
	}

	override protected void ApplyGlassesProfile(float exposure, float noiseMult)
	{
		super.ApplyGlassesProfile(exposure, noiseMult);
		if (DZ_WS_PredatorNightVisionState.m_Active)
			SetTargetValueColor(PostProcessEffectType.Glow, PPEGlow.PARAM_COLORIZATIONCOLOR, {0.35, 0.8, 1.0, 0.0}, PPEGlow.L_23_NVG, PPOperators.MULTIPLICATIVE);
	}
}
