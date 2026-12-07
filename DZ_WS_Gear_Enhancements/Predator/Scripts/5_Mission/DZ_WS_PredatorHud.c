class DZ_WS_PredatorHud
{
	protected Widget m_Root;
	protected TextWidget m_Text;
	protected string m_ValueText;
	protected int m_LastUpdate;
	protected bool m_HasUpdate;

	void DZ_WS_PredatorHud()
	{
		m_Root = GetGame().GetWorkspace().CreateWidgets("DZ_WS_Gear_Enhancements\\Predator\\GUI\\Layouts\\DZ_WS_PredatorHud.layout");
		if (!m_Root)
		{
			Error("[DZ_WS_Predator] Failed to create HUD");
			return;
		}
		m_Text = TextWidget.Cast(m_Root.FindAnyWidget("DZ_WS_PredatorHudText"));
		if (!m_Text)
			Error("[DZ_WS_Predator] HUD text widget is missing");
	}

	void Telemetry(CallType type, ParamsReadContext ctx, PlayerIdentity sender, Object target)
	{
		if (type != CallType.Client || target != GetGame().GetPlayer())
			return;

		Param9<float, float, float, float, float, float, float, float, float> data;
		if (!ctx.Read(data))
		{
			Error("[DZ_WS_Predator] Invalid vision telemetry");
			return;
		}

		string climateStatus = "KEIN STROM";
		if (data.param3 > 0)
		{
			climateStatus = "STANDBY";
			if (data.param4 > 0.01 && data.param5 > 0.001)
				climateStatus = "HEIZEN";
			else if (data.param4 > 0.01 && data.param5 < -0.001)
				climateStatus = "KUEHLEN";
		}
		string pack = "nicht verfuegbar";
		if (data.param6 >= 0)
			pack = Math.Round(data.param6 * 100).ToString() + "% | " + FormatTime(data.param7);
		string helmet = "nicht verfuegbar";
		if (data.param8 >= 0)
			helmet = Math.Round(data.param8 * 100).ToString() + "% | " + FormatTime(data.param9);

		m_ValueText = string.Format("Umgebung: %1 C\nWaermeempfinden: %2\nKlima: %3 | Bedarf: %4\nRucksack: %5\nHelm: %6", Math.Round(data.param1 * 10) / 10.0, Math.Round(data.param2 * 100).ToString() + "%", climateStatus, Math.Round(data.param4 * 100).ToString() + "%", pack, helmet);
		m_LastUpdate = GetGame().GetTime();
		m_HasUpdate = true;
	}

	protected string FormatTime(float seconds)
	{
		if (seconds < 0)
			return "Restzeit unbekannt";
		int minutes = Math.Floor(seconds / 60.0);
		int hours = minutes / 60;
		minutes = minutes % 60;
		return string.Format("ca. %1 h %2 min", hours, minutes);
	}

	void Update(bool visible, int mode)
	{
		if (!m_Root || !m_Text)
			return;

		m_Root.Show(visible);
		if (!visible)
		{
			m_HasUpdate = false;
			return;
		}
		string title = "PREDATOR | SICHT AUS";
		switch (mode)
		{
			case DZ_WS_PredatorVisionMode.NIGHT: title = "PREDATOR | NACHTSICHT"; break;
			case DZ_WS_PredatorVisionMode.THERMAL: title = "PREDATOR | FLIR"; break;
			case DZ_WS_PredatorVisionMode.HUNT: title = "PREDATOR | JAGDSICHT"; break;
			case DZ_WS_PredatorVisionMode.MOTION: title = "PREDATOR | BEWEGUNG"; break;
			case DZ_WS_PredatorVisionMode.TRAIL: title = "PREDATOR | SPUREN"; break;
		}
		if (!m_HasUpdate || GetGame().GetTime() - m_LastUpdate > 6000)
			m_Text.SetText(title + "\nWarte auf Serverdaten");
		else
			m_Text.SetText(title + "\n" + m_ValueText);
	}

	void Destroy()
	{
		if (m_Root)
			m_Root.Unlink();
		m_Root = null;
		m_Text = null;
	}
}
