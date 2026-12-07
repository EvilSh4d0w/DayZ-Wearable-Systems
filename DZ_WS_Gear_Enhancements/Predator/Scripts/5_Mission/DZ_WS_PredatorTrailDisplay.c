class DZ_WS_PredatorClientTrail
{
	int m_Id;
	int m_Expires;
	vector m_Position;

	void DZ_WS_PredatorClientTrail(int id, int expires, vector position)
	{
		m_Id = id;
		m_Expires = expires;
		m_Position = position;
	}
}

class DZ_WS_PredatorTrailDisplay
{
	protected Widget m_Root;
	protected CanvasWidget m_Canvas;
	protected ref array<ref DZ_WS_PredatorClientTrail> m_Trails = new array<ref DZ_WS_PredatorClientTrail>;

	void DZ_WS_PredatorTrailDisplay()
	{
		m_Root = GetGame().GetWorkspace().CreateWidgets("DZ_WS_Gear_Enhancements\\Predator\\GUI\\Layouts\\DZ_WS_PredatorTrail.layout");
		if (!m_Root)
		{
			Error("[DZ_WS_Predator] Failed to create trail canvas");
			return;
		}
		m_Canvas = CanvasWidget.Cast(m_Root.FindAnyWidget("DZ_WS_PredatorTrailCanvas"));
		if (!m_Canvas)
			Error("[DZ_WS_Predator] Trail canvas is missing");
	}

	void Trail(CallType type, ParamsReadContext ctx, PlayerIdentity sender, Object target)
	{
		if (type != CallType.Client || target != GetGame().GetPlayer())
			return;
		Param3<int, vector, int> data;
		if (!ctx.Read(data) || data.param3 < 0 || data.param3 >= DZ_WS_PredatorTrailStore.LIFETIME_MS)
		{
			Error("[DZ_WS_Predator] Invalid trail data");
			return;
		}
		foreach (DZ_WS_PredatorClientTrail trail: m_Trails)
		{
			if (trail.m_Id == data.param1)
				return;
		}
		if (m_Trails.Count() >= DZ_WS_PredatorTrailStore.MAX_SAMPLES)
			m_Trails.Remove(0);
		m_Trails.Insert(new DZ_WS_PredatorClientTrail(data.param1, GetGame().GetTime() + DZ_WS_PredatorTrailStore.LIFETIME_MS - data.param3, data.param2));
	}

	void Update(PlayerBase viewer, int mode, DZ_WS_PredatorTargets targets, bool visible)
	{
		if (!m_Root || !m_Canvas)
			return;
		bool showTrails = visible && mode == DZ_WS_PredatorVisionMode.TRAIL;
		bool showMotion = visible && mode == DZ_WS_PredatorVisionMode.MOTION;
		m_Root.Show(showTrails || showMotion);
		m_Canvas.Clear();
		int now = GetGame().GetTime();
		for (int i = m_Trails.Count() - 1; i >= 0; i--)
		{
			DZ_WS_PredatorClientTrail trail = m_Trails[i];
			if (now >= trail.m_Expires)
			{
				m_Trails.Remove(i);
				continue;
			}
			if (showTrails && viewer)
				DrawTrail(viewer, trail, now);
		}
		if (showMotion && viewer && targets)
		{
			foreach (Object target: targets.GetMotionTargets())
				DrawMotionTarget(target);
		}
	}

	protected void DrawTrail(PlayerBase viewer, DZ_WS_PredatorClientTrail trail, int now)
	{
		vector point = trail.m_Position + "0 0.12 0";
		vector camera = GetGame().GetCurrentCameraPosition();
		float distance = vector.Distance(camera, point);
		if (distance > DZ_WS_PredatorTrailStore.RANGE)
			return;

		vector contact;
		vector normal;
		int component;
		if (DayZPhysics.RaycastRV(camera, point, contact, normal, component, null, null, viewer, false, false, ObjIntersectView))
			return;
		vector screen = GetGame().GetScreenPosRelative(point);
		if (screen[2] <= 0 || screen[0] <= 0 || screen[0] >= 1 || screen[1] <= 0 || screen[1] >= 1)
			return;
		float width;
		float height;
		m_Canvas.GetScreenSize(width, height);
		float x = screen[0] * width;
		float y = screen[1] * height;
		float freshness = Math.Clamp((trail.m_Expires - now) / (float)DZ_WS_PredatorTrailStore.LIFETIME_MS, 0.0, 1.0);
		int color = ARGBF(0.25 + 0.75 * freshness, 0.9, 0.04, 0.02);
		float size = Math.Clamp(24.0 / Math.Max(distance, 1.0), 0.7, 1.8);
		m_Canvas.DrawLine(x - 7 * size, y, x + 7 * size, y, 5 * size, color);
		m_Canvas.DrawLine(x - 4 * size, y - 4 * size, x + 3 * size, y + 5 * size, 4 * size, color);
		m_Canvas.DrawLine(x + 4 * size, y - 3 * size, x + 7 * size, y - 5 * size, 3 * size, color);
	}

	protected void DrawMotionTarget(Object target)
	{
		if (!target || target.ToDelete())
			return;
		vector screen = GetGame().GetScreenPosRelative(target.GetPosition() + "0 1 0");
		if (screen[2] <= 0 || screen[0] <= 0 || screen[0] >= 1 || screen[1] <= 0 || screen[1] >= 1)
			return;
		float width;
		float height;
		m_Canvas.GetScreenSize(width, height);
		float x = screen[0] * width;
		float y = screen[1] * height;
		int color = ARGBF(1.0, 1.0, 0.02, 0.02);
		m_Canvas.DrawLine(x, y - 18, x - 16, y + 12, 2, color);
		m_Canvas.DrawLine(x - 16, y + 12, x + 16, y + 12, 2, color);
		m_Canvas.DrawLine(x + 16, y + 12, x, y - 18, 2, color);
	}

	void Destroy()
	{
		m_Trails.Clear();
		if (m_Root)
			m_Root.Unlink();
		m_Root = null;
		m_Canvas = null;
	}
}
