class DZ_WS_PredatorTrailSample
{
	int m_Id;
	int m_Time;
	vector m_Position;

	void DZ_WS_PredatorTrailSample(int id, int time, vector position)
	{
		m_Id = id;
		m_Time = time;
		m_Position = position;
	}
}

class DZ_WS_PredatorTrailStore
{
	static const int LIFETIME_MS = 120000;
	static const int MAX_SAMPLES = 512;
	static const int MAX_SEND = 48;
	static const float RANGE = 35.0;
	protected static int m_NextId;
	protected static ref array<ref DZ_WS_PredatorTrailSample> m_Samples;

	static void Record(vector position)
	{
		if (!m_Samples)
			m_Samples = new array<ref DZ_WS_PredatorTrailSample>;
		int now = GetGame().GetTime();
		Prune(now);
		while (m_Samples.Count() >= MAX_SAMPLES)
			m_Samples.Remove(0);
		m_NextId++;
		m_Samples.Insert(new DZ_WS_PredatorTrailSample(m_NextId, now, position));
	}

	static bool RecordOnGround(EntityAI entity, vector position)
	{
		vector contact;
		vector normal;
		int component;
		if (!DayZPhysics.RaycastRV(position + "0 0.5 0", position - "0 2 0", contact, normal, component, null, null, entity, false, false, ObjIntersectGeom))
			return false;
		Record(contact);
		return true;
	}

	protected static void Prune(int now)
	{
		if (!m_Samples)
			return;
		for (int i = m_Samples.Count() - 1; i >= 0; i--)
		{
			if (now - m_Samples[i].m_Time >= LIFETIME_MS)
				m_Samples.Remove(i);
		}
	}

	static void SendNearby(PlayerBase viewer)
	{
		if (!m_Samples || !viewer || !viewer.GetIdentity())
			return;
		int now = GetGame().GetTime();
		Prune(now);
		int sent = 0;
		for (int i = m_Samples.Count() - 1; i >= 0 && sent < MAX_SEND; i--)
		{
			DZ_WS_PredatorTrailSample sample = m_Samples[i];
			if (vector.Distance(viewer.GetPosition(), sample.m_Position) > RANGE)
				continue;
			GetRPCManager().SendRPC(DZ_WS_PredatorVision.RPC_NAMESPACE, "Trail", new Param3<int, vector, int>(sample.m_Id, sample.m_Position, now - sample.m_Time), false, viewer.GetIdentity(), viewer);
			sent++;
		}
	}

	static void Clear()
	{
		if (m_Samples)
			m_Samples.Clear();
		m_NextId = 0;
	}
}

modded class PlayerBase
{
	protected int m_DZ_WS_NextTrailSample;
	protected vector m_DZ_WS_LastTrailPosition;
	protected bool m_DZ_WS_HasTrailPosition;

	override void OnScheduledTick(float deltaTime)
	{
		super.OnScheduledTick(deltaTime);
		if (!g_Game.IsServer())
			return;
		if (!IsAlive() || !IsPlayerSelected() || GetBleedingBits() == 0)
		{
			m_DZ_WS_HasTrailPosition = false;
			return;
		}

		int now = GetGame().GetTime();
		if (now < m_DZ_WS_NextTrailSample)
			return;
		m_DZ_WS_NextTrailSample = now + 2000;
		vector position = GetPosition();
		if (m_DZ_WS_HasTrailPosition && vector.Distance(position, m_DZ_WS_LastTrailPosition) < 0.8)
			return;

		if (!DZ_WS_PredatorTrailStore.RecordOnGround(this, position))
			return;

		m_DZ_WS_LastTrailPosition = position;
		m_DZ_WS_HasTrailPosition = true;
	}
}

modded class AnimalBase
{
	protected int m_DZ_WS_AnimalTrailUntil;
	protected vector m_DZ_WS_AnimalTrailPosition;
	protected bool m_DZ_WS_AnimalTrailHasPosition;
	protected bool m_DZ_WS_AnimalTrailRunning;

	override void EEHitBy(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
	{
		super.EEHitBy(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);
		if (!g_Game.IsServer() || !IsAlive() || !damageResult)
			return;
		if (damageType != DamageType.FIRE_ARM && damageType != DamageType.CLOSE_COMBAT && damageType != DamageType.EXPLOSION)
			return;
		if (damageResult.GetDamage(dmgZone, "Health") <= 0)
			return;

		m_DZ_WS_AnimalTrailUntil = GetGame().GetTime() + 120000;
		if (!m_DZ_WS_AnimalTrailRunning)
		{
			m_DZ_WS_AnimalTrailHasPosition = false;
			m_DZ_WS_AnimalTrailRunning = true;
			DZ_WS_RecordAnimalTrail();
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(DZ_WS_RecordAnimalTrail, 2000, true);
		}
	}

	protected void DZ_WS_RecordAnimalTrail()
	{
		if (!IsAlive() || GetGame().GetTime() >= m_DZ_WS_AnimalTrailUntil)
		{
			DZ_WS_StopAnimalTrail();
			return;
		}
		vector position = GetPosition();
		if (m_DZ_WS_AnimalTrailHasPosition && vector.Distance(position, m_DZ_WS_AnimalTrailPosition) < 0.8)
			return;
		if (!DZ_WS_PredatorTrailStore.RecordOnGround(this, position))
			return;
		m_DZ_WS_AnimalTrailPosition = position;
		m_DZ_WS_AnimalTrailHasPosition = true;
	}

	protected void DZ_WS_StopAnimalTrail()
	{
		if (m_DZ_WS_AnimalTrailRunning)
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(DZ_WS_RecordAnimalTrail);
		m_DZ_WS_AnimalTrailRunning = false;
		m_DZ_WS_AnimalTrailHasPosition = false;
	}

	override void EEDelete(EntityAI parent)
	{
		if (g_Game.IsServer())
			DZ_WS_StopAnimalTrail();
		super.EEDelete(parent);
	}
}
