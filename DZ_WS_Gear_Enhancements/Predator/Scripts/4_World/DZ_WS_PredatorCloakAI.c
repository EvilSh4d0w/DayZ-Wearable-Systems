class DZ_WS_PredatorCloakAI
{
	static const bool EXPERIMENTAL_INFECTED_VISION = true;
	static const bool EXPERIMENTAL_VISION_DIAGNOSTIC = true;
	static const bool EXPERIMENTAL_AI_TRANSITION_DIAGNOSTIC = true;
	static const bool EXPERIMENTAL_PLAYER_NOISE_DIAGNOSTIC = true;
	static const bool EXPERIMENTAL_CLOAK_NOISE_SUPPRESSION = true;
	static const float CLOAK_NOISE_FACTOR = 0.25;
	static const float NO_BONUS_DISTANCE = 2.5;
	static const float FULL_BONUS_DISTANCE = 10.0;
	static const float FULL_BONUS_FACTOR = 0.25;
	static const float DIAGNOSTIC_RANGE = 60.0;
	protected static int s_NextPlayerDiagnosticId;
	protected static int s_NextInfectedDiagnosticId;
	protected static int s_NextPlayerScan;
	protected static ref array<PlayerBase> s_DiagnosticPlayers = new array<PlayerBase>;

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

	static float GetVisionFactor(float distance)
	{
		float bonus = Math.Clamp((distance - NO_BONUS_DISTANCE) / (FULL_BONUS_DISTANCE - NO_BONUS_DISTANCE), 0.0, 1.0);
		return 1.0 - bonus * (1.0 - FULL_BONUS_FACTOR);
	}

	static bool DampenNoise(bool server, bool cloaked)
	{
		return EXPERIMENTAL_CLOAK_NOISE_SUPPRESSION && server && cloaked;
	}

	static bool IsDiagnosticPlayer(PlayerBase player)
	{
		return player && !player.ToDelete() && player.IsAlive() && player.GetInventory() && DZ_WS_PredatorProtection.HasCompleteSet(player);
	}

	static array<PlayerBase> GetDiagnosticPlayers(int now)
	{
		if (now >= s_NextPlayerScan)
		{
			s_NextPlayerScan = now + 1000;
			s_DiagnosticPlayers.Clear();
			array<Man> players = new array<Man>;
			GetGame().GetPlayers(players);
			foreach (Man man: players)
			{
				PlayerBase player = PlayerBase.Cast(man);
				if (IsDiagnosticPlayer(player))
					s_DiagnosticPlayers.Insert(player);
			}
		}
		return s_DiagnosticPlayers;
	}

	static string ConfigValue(string path)
	{
		if (!GetGame().ConfigIsExisting(path))
			return "unavailable";
		return GetGame().ConfigGetFloat(path).ToString();
	}
}

class DZ_WS_PredatorAIPairDiagnostic
{
	PlayerBase m_Player;
	int m_LastMind;
	EntityAI m_LastTarget;
	bool m_LastCloaked;
	bool m_LastAlerted;
	int m_LastAlert;
	bool m_HasSnapshot;
	int m_LastReport;
	int m_PendingTransitions;
	string m_FirstPendingTransition;
	string m_LastPendingTransition;
	int m_FirstPlayerTargetAt = -1;
	int m_FirstAlertAt = -1;
	int m_VisionCalls;
	int m_VisionTime;
	float m_VisionBaseline;
	float m_VisionFactor;
	float m_VisionResult;
	int m_EligibilityCalls;
	int m_EligibilityTime;
	bool m_Eligible;
	protected ref array<string> m_Recent = new array<string>;

	void DZ_WS_PredatorAIPairDiagnostic(PlayerBase player)
	{
		m_Player = player;
	}

	void Remember(string snapshot)
	{
		if (m_Recent.Count() >= 10)
			m_Recent.RemoveOrdered(0);
		m_Recent.Insert(snapshot);
	}

	void RememberTransition(string transition)
	{
		if (m_PendingTransitions == 0)
			m_FirstPendingTransition = transition;
		m_LastPendingTransition = transition;
		m_PendingTransitions++;
	}

	void FlushHistory(int infectedId)
	{
		foreach (string snapshot: m_Recent)
			Print(string.Format("[DZ_WS_Predator] AI history: infected=%1 player=%2 ", infectedId, m_Player.DZ_WS_GetAIDiagnosticId()) + snapshot);
		m_Recent.Clear();
	}
}

modded class PlayerBase
{
	protected int m_DZ_WS_AIDiagnosticId;
	protected int m_DZ_WS_NextNoiseDiagnostic;
	protected int m_DZ_WS_SuppressedNoiseDiagnostics;
	protected int m_DZ_WS_NoiseTime;
	protected string m_DZ_WS_NoiseKind = "none";
	protected float m_DZ_WS_NoiseOriginal;
	protected float m_DZ_WS_NoiseEffective;
	protected int m_DZ_WS_DampenedNoises;
	protected int m_DZ_WS_CloakChangedAt;
	protected string m_DZ_WS_AnimationNoiseKind;
	protected bool m_DZ_WS_ReportedHostedNoise;
	protected int m_DZ_WS_NextEnvironmentDiagnostic;
	protected string m_DZ_WS_EnvironmentNoise = "unavailable";

	int DZ_WS_GetAIDiagnosticId()
	{
		if (!m_DZ_WS_AIDiagnosticId)
			m_DZ_WS_AIDiagnosticId = DZ_WS_PredatorCloakAI.NextPlayerDiagnosticId();
		return m_DZ_WS_AIDiagnosticId;
	}

	override void DZ_WS_SetCloaked(bool active)
	{
		bool previous = DZ_WS_IsCloaked();
		super.DZ_WS_SetCloaked(active);
		if (GetGame().IsServer() && previous != DZ_WS_IsCloaked())
			DZ_WS_ReportCloakChange(DZ_WS_IsCloaked());
	}

	override void AddNoise(NoiseParams noisePar, float noiseMultiplier = 1.0)
	{
		bool dampened = DZ_WS_PredatorCloakAI.DampenNoise(GetGame().IsServer(), DZ_WS_IsCloaked());
		float effectiveMultiplier = noiseMultiplier;
		if (dampened)
			effectiveMultiplier *= DZ_WS_PredatorCloakAI.CLOAK_NOISE_FACTOR;
		super.AddNoise(noisePar, effectiveMultiplier);
		if (!GetGame().IsServer() || !noisePar)
			return;

		int now = GetGame().GetTime();
		m_DZ_WS_NoiseTime = now;
		m_DZ_WS_NoiseKind = DZ_WS_GetNoiseKind(noisePar);
		m_DZ_WS_NoiseOriginal = noiseMultiplier;
		m_DZ_WS_NoiseEffective = effectiveMultiplier;
		if (dampened)
			m_DZ_WS_DampenedNoises++;
		if (!DZ_WS_PredatorCloakAI.EXPERIMENTAL_PLAYER_NOISE_DIAGNOSTIC || !DZ_WS_PredatorCloakAI.IsDiagnosticPlayer(this))
			return;
		if (now < m_DZ_WS_NextNoiseDiagnostic)
		{
			m_DZ_WS_SuppressedNoiseDiagnostics++;
			return;
		}
		m_DZ_WS_NextNoiseDiagnostic = now + 1000;
		string noise = string.Format(" kind=%1 original=%2 effective=%3 dampenedTotal=%4 suppressedSinceLast=%5", m_DZ_WS_NoiseKind, noiseMultiplier, m_DZ_WS_NoiseEffective, m_DZ_WS_DampenedNoises, m_DZ_WS_SuppressedNoiseDiagnostics);
		Print(string.Format("[DZ_WS_Predator] AI noise source: timeMs=%1 player=%2 cloaked=%3", now, DZ_WS_GetAIDiagnosticId(), DZ_WS_IsCloaked()) + noise);
		m_DZ_WS_SuppressedNoiseDiagnostics = 0;
	}

	protected string DZ_WS_GetNoiseKind(NoiseParams noise)
	{
		if (m_DZ_WS_AnimationNoiseKind != "")
			return m_DZ_WS_AnimationNoiseKind;
		DayZPlayerType type = GetDayZPlayerType();
		if (type)
		{
			if (noise == type.GetNoiseParamsStand()) return "step_stand";
			if (noise == type.GetNoiseParamsCrouch()) return "step_crouch";
			if (noise == type.GetNoiseParamsProne()) return "step_prone";
			if (noise == type.GetNoiseParamsLandLight()) return "land_light";
			if (noise == type.GetNoiseParamsLandHeavy()) return "land_heavy";
			if (noise == type.GetNoiseParamsWhisper()) return "voip_whisper";
			if (noise == type.GetNoiseParamsTalk()) return "voip_talk";
			if (noise == type.GetNoiseParamsShout()) return "voip_shout";
		}
		return "other_player_noise";
	}

	override void ProcessSoundEvent(string pEventType, string pUserString, int pUserInt)
	{
		if (DZ_WS_PredatorCloakAI.DampenNoise(GetGame().IsServer(), DZ_WS_IsCloaked()) && GetGame().IsDedicatedServer())
		{
			DayZPlayerType type = GetDayZPlayerType();
			DayZPlayerTypeAnimTable table;
			if (type)
				table = type.GetSoundTable();
			if (table)
			{
				AnimSoundEvent soundEvent = table.GetSoundEvent(pUserInt);
				if (soundEvent && soundEvent.m_NoiseParams)
				{
					m_DZ_WS_AnimationNoiseKind = "animation_" + pUserInt.ToString();
					AddNoise(soundEvent.m_NoiseParams);
					m_DZ_WS_AnimationNoiseKind = "";
				}
			}
			return;
		}
		if (DZ_WS_PredatorCloakAI.DampenNoise(GetGame().IsServer(), DZ_WS_IsCloaked()) && !m_DZ_WS_ReportedHostedNoise)
		{
			m_DZ_WS_ReportedHostedNoise = true;
			Print("[DZ_WS_Predator] AI noise damping limitation: hosted-server animation sound path is unchanged");
		}
		super.ProcessSoundEvent(pEventType, pUserString, pUserInt);
	}

	override bool CanBeTargetedByAI(EntityAI ai)
	{
		bool eligible = super.CanBeTargetedByAI(ai);
		if (GetGame().IsServer() && DZ_WS_PredatorCloakAI.EXPERIMENTAL_AI_TRANSITION_DIAGNOSTIC)
		{
			ZombieBase zombie = ZombieBase.Cast(ai);
			if (zombie)
				zombie.DZ_WS_RecordEligibility(this, eligible);
		}
		return eligible;
	}

	void DZ_WS_ReportCloakChange(bool active)
	{
		m_DZ_WS_CloakChangedAt = GetGame().GetTime();
		if (DZ_WS_PredatorCloakAI.EXPERIMENTAL_AI_TRANSITION_DIAGNOSTIC)
			Print(string.Format("[DZ_WS_Predator] AI cloak change: timeMs=%1 player=%2 active=%3 noiseDamping=%4", m_DZ_WS_CloakChangedAt, DZ_WS_GetAIDiagnosticId(), active, DZ_WS_PredatorCloakAI.DampenNoise(true, active)));
	}

	string DZ_WS_GetNoiseDiagnostic(int now)
	{
		int age = -1;
		if (m_DZ_WS_NoiseKind != "none")
			age = now - m_DZ_WS_NoiseTime;
		if (now >= m_DZ_WS_NextEnvironmentDiagnostic)
		{
			m_DZ_WS_NextEnvironmentDiagnostic = now + 1000;
			NoiseSystem noiseSystem = GetGame().GetNoiseSystem();
			if (noiseSystem)
				m_DZ_WS_EnvironmentNoise = noiseSystem.GetEnvironmentNoiseReduction(GetPosition()).ToString();
			else
				m_DZ_WS_EnvironmentNoise = "unavailable";
		}
		string noise = string.Format(" noiseAgeMs=%1 noiseKind=%2 noiseOriginal=%3 noiseEffective=%4 dampenedTotal=%5", age, m_DZ_WS_NoiseKind, m_DZ_WS_NoiseOriginal, m_DZ_WS_NoiseEffective, m_DZ_WS_DampenedNoises);
		return noise + string.Format(" cloakChangedAt=%1 environmentNoiseReduction=%2", m_DZ_WS_CloakChangedAt, m_DZ_WS_EnvironmentNoise);
	}
}

modded class ZombieBase
{
	protected int m_DZ_WS_AIDiagnosticId;
	protected int m_DZ_WS_NextTransitionDiagnostic;
	protected ref array<ref DZ_WS_PredatorAIPairDiagnostic> m_DZ_WS_Pairs = new array<ref DZ_WS_PredatorAIPairDiagnostic>;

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
		m_DZ_WS_NextTransitionDiagnostic = now + 100;
		for (int i = m_DZ_WS_Pairs.Count() - 1; i >= 0; i--)
		{
			if (!DZ_WS_PredatorCloakAI.IsDiagnosticPlayer(m_DZ_WS_Pairs[i].m_Player) || vector.Distance(GetPosition(), m_DZ_WS_Pairs[i].m_Player.GetPosition()) > DZ_WS_PredatorCloakAI.DIAGNOSTIC_RANGE)
				m_DZ_WS_Pairs.Remove(i);
		}
		DayZInfectedInputController controller = GetInputController();
		if (!controller)
			return;

		int mind = controller.GetMindState();
		EntityAI target = controller.GetTargetEntity();
		array<PlayerBase> players = DZ_WS_PredatorCloakAI.GetDiagnosticPlayers(now);
		foreach (PlayerBase player: players)
		{
			DZ_WS_PredatorAIPairDiagnostic pair = DZ_WS_GetDiagnosticPair(player);
			if (pair)
				DZ_WS_ReportAIObservation(pair, now, pCurrentCommandID, mind, target, controller);
		}
		if (m_DZ_WS_Pairs.Count() == 0)
			m_DZ_WS_NextTransitionDiagnostic = now + 1000;
	}

	DZ_WS_PredatorAIPairDiagnostic DZ_WS_GetDiagnosticPair(PlayerBase player)
	{
		if (!GetGame().IsServer() || !IsAlive() || !DZ_WS_PredatorCloakAI.EXPERIMENTAL_AI_TRANSITION_DIAGNOSTIC || !DZ_WS_PredatorCloakAI.IsDiagnosticPlayer(player) || vector.Distance(GetPosition(), player.GetPosition()) > DZ_WS_PredatorCloakAI.DIAGNOSTIC_RANGE)
			return null;
		foreach (DZ_WS_PredatorAIPairDiagnostic pair: m_DZ_WS_Pairs)
		{
			if (pair.m_Player == player)
				return pair;
		}
		DZ_WS_PredatorAIPairDiagnostic created = new DZ_WS_PredatorAIPairDiagnostic(player);
		m_DZ_WS_Pairs.Insert(created);
		return created;
	}

	void DZ_WS_RecordEligibility(PlayerBase player, bool eligible)
	{
		DZ_WS_PredatorAIPairDiagnostic pair = DZ_WS_GetDiagnosticPair(player);
		if (!pair)
			return;
		if (pair.m_EligibilityCalls > 0 && pair.m_Eligible != eligible)
			pair.RememberTransition(string.Format("timeMs=%1 eligibleBefore=%2 eligibleNow=%3", GetGame().GetTime(), pair.m_Eligible, eligible));
		pair.m_EligibilityCalls++;
		pair.m_EligibilityTime = GetGame().GetTime();
		pair.m_Eligible = eligible;
	}

	void DZ_WS_RecordVision(PlayerBase player, float baseline, float factor)
	{
		DZ_WS_PredatorAIPairDiagnostic pair = DZ_WS_GetDiagnosticPair(player);
		if (!pair)
			return;
		pair.m_VisionCalls++;
		pair.m_VisionTime = GetGame().GetTime();
		pair.m_VisionBaseline = baseline;
		pair.m_VisionFactor = factor;
		pair.m_VisionResult = baseline * factor;
	}

	protected string DZ_WS_TargetLabel(EntityAI target, PlayerBase player)
	{
		if (target == player)
			return "player";
		if (!target)
			return "none";
		PlayerBase otherPlayer = PlayerBase.Cast(target);
		if (otherPlayer)
			return "other_player_" + otherPlayer.DZ_WS_GetAIDiagnosticId().ToString();
		return target.GetType();
	}

	protected void DZ_WS_ReportAIObservation(DZ_WS_PredatorAIPairDiagnostic pair, int now, int command, int mind, EntityAI target, DayZInfectedInputController controller)
	{
		PlayerBase player = pair.m_Player;
		bool initial = !pair.m_HasSnapshot;
		bool cloaked = player.DZ_WS_IsCloaked();
		bool alerted = controller.IsAlerted();
		int alert = controller.GetAlertLevel();
		string directionDiagnostic = DZ_WS_GetDirectionDiagnostic(player, controller);
		bool changed = !initial && (mind != pair.m_LastMind || target != pair.m_LastTarget || cloaked != pair.m_LastCloaked || alerted != pair.m_LastAlerted || alert != pair.m_LastAlert);
		if (changed)
		{
			string pending = string.Format("timeMs=%1 mindBefore=%2 mindNow=%3 targetBefore=%4 targetNow=%5", now, pair.m_LastMind, mind, DZ_WS_TargetLabel(pair.m_LastTarget, player), DZ_WS_TargetLabel(target, player));
			pending += string.Format(" cloakedBefore=%1 cloakedNow=%2 alertBefore=%3 alertNow=%4", pair.m_LastCloaked, cloaked, pair.m_LastAlert, alert);
			pending += string.Format(" distance=%1m", vector.Distance(GetPosition(), player.GetPosition())) + directionDiagnostic;
			pair.RememberTransition(pending);
		}
		if (target == player && pair.m_FirstPlayerTargetAt < 0)
			pair.m_FirstPlayerTargetAt = now;
		if ((alerted || mind >= DayZInfectedConstants.MINDSTATE_DISTURBED) && pair.m_FirstAlertAt < 0)
			pair.m_FirstAlertAt = now;
		HumanMovementState movement = new HumanMovementState;
		player.GetMovementState(movement);
		int visionAge = -1;
		if (pair.m_VisionCalls > 0)
			visionAge = now - pair.m_VisionTime;
		string context = string.Format(" distance=%1m cloaked=%2 stance=%3 movement=%4 command=%5", vector.Distance(GetPosition(), player.GetPosition()), cloaked, movement.m_iStanceIdx, movement.m_iMovement, command);
		float currentVisionFactor = 1.0;
		if (cloaked && DZ_WS_PredatorCloakAI.EXPERIMENTAL_INFECTED_VISION)
			currentVisionFactor = DZ_WS_PredatorCloakAI.GetVisionFactor(vector.Distance(GetPosition(), player.GetPosition()));
		context += string.Format(" currentVisionFactor=%1", currentVisionFactor);
		string snapshot = string.Format("timeMs=%1 mind=%2 target=%3 alert=%4 alertIn=%5", now, mind, DZ_WS_TargetLabel(target, player), alert, controller.GetAlertInLevel()) + context;
		if (changed)
			snapshot += string.Format(" changed=1 mindBefore=%1 targetBefore=%2", pair.m_LastMind, DZ_WS_TargetLabel(pair.m_LastTarget, player));
		snapshot += string.Format(" visionAgeMs=%1 baseline=%2 factor=%3 result=%4", visionAge, pair.m_VisionBaseline, pair.m_VisionFactor, pair.m_VisionResult);
		snapshot += directionDiagnostic;
		snapshot += player.DZ_WS_GetNoiseDiagnostic(now);
		pair.Remember(snapshot);
		bool report = initial || (pair.m_PendingTransitions > 0 && now - pair.m_LastReport >= 1000) || now - pair.m_LastReport >= 5000;
		if (report)
		{
			string transition = string.Format(" initial=%1 mindBefore=%2 mindNow=%3 targetBefore=%4 targetNow=%5", initial, pair.m_LastMind, mind, DZ_WS_TargetLabel(pair.m_LastTarget, player), DZ_WS_TargetLabel(target, player));
			Print(string.Format("[DZ_WS_Predator] AI observation: timeMs=%1 infected=%2 class=%3 player=%4", now, DZ_WS_GetAIDiagnosticId(), GetType(), player.DZ_WS_GetAIDiagnosticId()) + context + transition);
			Print(string.Format("[DZ_WS_Predator] AI details: infected=%1 player=%2 alerted=%3 alert=%4 alertIn=%5 transitionsSinceLast=%6", DZ_WS_GetAIDiagnosticId(), player.DZ_WS_GetAIDiagnosticId(), alerted, alert, controller.GetAlertInLevel(), pair.m_PendingTransitions));
			Print(string.Format("[DZ_WS_Predator] AI first observation: infected=%1 player=%2 firstAlertAt=%3 firstPlayerTargetAt=%4", DZ_WS_GetAIDiagnosticId(), player.DZ_WS_GetAIDiagnosticId(), pair.m_FirstAlertAt, pair.m_FirstPlayerTargetAt));
			if (pair.m_PendingTransitions > 0)
			{
				Print(string.Format("[DZ_WS_Predator] AI first pending transition: infected=%1 player=%2 ", DZ_WS_GetAIDiagnosticId(), player.DZ_WS_GetAIDiagnosticId()) + pair.m_FirstPendingTransition);
				if (pair.m_PendingTransitions > 1)
					Print(string.Format("[DZ_WS_Predator] AI last pending transition: infected=%1 player=%2 ", DZ_WS_GetAIDiagnosticId(), player.DZ_WS_GetAIDiagnosticId()) + pair.m_LastPendingTransition);
			}
			string eligibility = "unobserved";
			int eligibilityAge = -1;
			if (pair.m_EligibilityCalls > 0)
			{
				eligibility = pair.m_Eligible.ToString();
				eligibilityAge = now - pair.m_EligibilityTime;
			}
			Print(string.Format("[DZ_WS_Predator] AI hooks: infected=%1 player=%2 visionCalls=%3 eligibilityCalls=%4 eligible=%5 eligibilityAgeMs=%6", DZ_WS_GetAIDiagnosticId(), player.DZ_WS_GetAIDiagnosticId(), pair.m_VisionCalls, pair.m_EligibilityCalls, eligibility, eligibilityAge));
			DZ_WS_ReportGeometry(player, controller, now, directionDiagnostic);
			int year, month, day, hour, minute;
			GetGame().GetWorld().GetDate(year, month, day, hour, minute);
			Weather weather = GetGame().GetWeather();
			if (weather)
				Print(string.Format("[DZ_WS_Predator] AI weather: infected=%1 player=%2 hour=%3 minute=%4 rain=%5 fog=%6 overcast=%7 windSpeed=%8", DZ_WS_GetAIDiagnosticId(), player.DZ_WS_GetAIDiagnosticId(), hour, minute, weather.GetRain().GetActual(), weather.GetFog().GetActual(), weather.GetOvercast().GetActual(), weather.GetWindSpeed()));
			if (initial)
				DZ_WS_ReportInfectedConfig();
			pair.FlushHistory(DZ_WS_GetAIDiagnosticId());
			pair.m_LastReport = now;
			pair.m_PendingTransitions = 0;
			pair.m_FirstPendingTransition = "";
			pair.m_LastPendingTransition = "";
		}
		pair.m_LastMind = mind;
		pair.m_LastTarget = target;
		pair.m_LastCloaked = cloaked;
		pair.m_LastAlerted = alerted;
		pair.m_LastAlert = alert;
		pair.m_HasSnapshot = true;
	}

	protected string DZ_WS_GetDirectionDiagnostic(PlayerBase player, DayZInfectedInputController controller)
	{
		vector direction = player.GetPosition() - GetPosition();
		string facingDot = "unavailable";
		string lookDot = "unavailable";
		vector bodyDirection = GetDirection();
		vector lookDirection = controller.GetLookAtDirectionWS();
		if (direction.Length() > 0)
		{
			direction.Normalize();
			if (bodyDirection.Length() > 0)
			{
				bodyDirection.Normalize();
				facingDot = Math.Clamp(vector.Dot(bodyDirection, direction), -1.0, 1.0).ToString();
			}
			if (controller.IsLookAtEnabled() && lookDirection.Length() > 0)
			{
				vector normalizedLook = lookDirection;
				normalizedLook.Normalize();
				lookDot = Math.Clamp(vector.Dot(normalizedLook, direction), -1.0, 1.0).ToString();
			}
		}
		return string.Format(" bodyDirection=%1 facingDot=%2 lookEnabled=%3 lookDirection=%4 lookDot=%5", bodyDirection, facingDot, controller.IsLookAtEnabled(), lookDirection, lookDot);
	}

	protected void DZ_WS_ReportGeometry(PlayerBase player, DayZInfectedInputController controller, int now, string directionDiagnostic)
	{
		vector from = GetPosition() + "0 1.6 0";
		vector to = player.GetPosition() + "0 1 0";
		int bone = player.GetBoneIndexByName("Spine3");
		if (bone >= 0)
			to = player.GetBonePositionWS(bone);
		vector contact;
		vector normal;
		int component;
		set<Object> objects = new set<Object>;
		bool hit = DayZPhysics.RaycastRV(from, to, contact, normal, component, objects, null, this, true, false, ObjIntersectView);
		string ray = "clear";
		if (hit)
		{
			ray = "terrain_or_unknown";
			if (objects.Count() > 0 && objects[0])
			{
				Object first = objects[0];
				EntityAI entity = EntityAI.Cast(first);
				if (first == player || (entity && entity.GetHierarchyRootPlayer() == player))
					ray = "player";
				else
					ray = first.GetType();
			}
		}
		string geometry = string.Format(" position=%1 orientation=%2 approximateChestRay=%3", GetPosition(), GetOrientation(), ray);
		string movement = string.Format(" speed=%1 turnSpeed=%2 heading=%3", controller.GetMovementSpeed(), controller.GetTurnSpeed(), controller.GetHeading());
		Print(string.Format("[DZ_WS_Predator] AI geometry: timeMs=%1 infected=%2 player=%3 health=%4", now, DZ_WS_GetAIDiagnosticId(), player.DZ_WS_GetAIDiagnosticId(), GetHealth("", "Health")) + geometry + directionDiagnostic + movement);
	}

	protected void DZ_WS_ReportInfectedConfig()
	{
		string template;
		string path = "CfgVehicles " + GetType() + " aiAgentTemplate";
		if (GetGame().ConfigIsExisting(path))
			GetGame().ConfigGetText(path, template);
		if (template == "")
			template = "unavailable";
		string behaviour = "CfgAIBehaviours " + template + " TargetSystemDZBase";
		string vision = string.Format(" visionRangeMin=%1 visionRangeMax=%2 visionCloseRange=%3 visionProximityRange=%4", DZ_WS_PredatorCloakAI.ConfigValue(behaviour + " visionRangeMin"), DZ_WS_PredatorCloakAI.ConfigValue(behaviour + " visionRangeMax"), DZ_WS_PredatorCloakAI.ConfigValue(behaviour + " visionCloseRange"), DZ_WS_PredatorCloakAI.ConfigValue(behaviour + " visionProximityRange"));
		vision += string.Format(" visionFov=%1 visionPeripheralFov=%2 visionPeripheralRangeMin=%3 visionPeripheralRangeMax=%4", DZ_WS_PredatorCloakAI.ConfigValue(behaviour + " visionFov"), DZ_WS_PredatorCloakAI.ConfigValue(behaviour + " visionPeripheralFov"), DZ_WS_PredatorCloakAI.ConfigValue(behaviour + " visionPeripheralRangeMin"), DZ_WS_PredatorCloakAI.ConfigValue(behaviour + " visionPeripheralRangeMax"));
		Print(string.Format("[DZ_WS_Predator] AI config: infected=%1 class=%2 template=%3 agentAvailable=%4", DZ_WS_GetAIDiagnosticId(), GetType(), template, GetAIAgent() != null) + " visionConfigPath=" + behaviour + vision);
	}

	override void EEKilled(Object killer)
	{
		if (GetGame().IsServer() && DZ_WS_PredatorCloakAI.EXPERIMENTAL_AI_TRANSITION_DIAGNOSTIC && m_DZ_WS_Pairs.Count() > 0)
		{
			string killerType = "unknown";
			if (killer)
				killerType = killer.GetType();
			Print(string.Format("[DZ_WS_Predator] AI death: timeMs=%1 infected=%2 class=%3 killerType=%4", GetGame().GetTime(), DZ_WS_GetAIDiagnosticId(), GetType(), killerType));
			foreach (DZ_WS_PredatorAIPairDiagnostic pair: m_DZ_WS_Pairs)
			{
				if (pair.m_Player && !pair.m_Player.ToDelete())
					pair.FlushHistory(DZ_WS_GetAIDiagnosticId());
			}
		}
		m_DZ_WS_Pairs.Clear();
		super.EEKilled(killer);
	}
}

modded class AITargetCallbacksPlayer
{
	protected PlayerBase m_DZ_WS_CloakPlayer;
	protected ref set<string> m_DZ_WS_ReportedApplicants = new set<string>;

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
		bool report = DZ_WS_PredatorCloakAI.EXPERIMENTAL_VISION_DIAGNOSTIC && DZ_WS_PredatorCloakAI.IsDiagnosticPlayer(m_DZ_WS_CloakPlayer);
		if (!applyFactor && !report)
			return baseline;

		DayZInfected infected = DayZInfected.Cast(pApplicant);
		if (!infected)
		{
			if (report && cloaked)
			{
				string applicant = "null";
				if (pApplicant)
					applicant = pApplicant.GetType();
				if (m_DZ_WS_ReportedApplicants.Find(applicant) == -1)
				{
					m_DZ_WS_ReportedApplicants.Insert(applicant);
					Print(string.Format("[DZ_WS_Predator] Cloak vision callback: applicant=%1 is not an infected; unchanged", applicant));
				}
			}
			return baseline;
		}

		float distance = vector.Distance(m_DZ_WS_CloakPlayer.GetPosition(), infected.GetPosition());
		float factor = 1.0;
		if (applyFactor)
			factor = DZ_WS_PredatorCloakAI.GetVisionFactor(distance);
		if (report)
		{
			ZombieBase zombie = ZombieBase.Cast(infected);
			if (zombie)
				zombie.DZ_WS_RecordVision(m_DZ_WS_CloakPlayer, baseline, factor);
			else if (m_DZ_WS_ReportedApplicants.Find(infected.GetType()) == -1)
			{
				m_DZ_WS_ReportedApplicants.Insert(infected.GetType());
				Print(string.Format("[DZ_WS_Predator] Cloak vision callback: applicant=%1 has no ZombieBase pair diagnostic; factor=%2", infected.GetType(), factor));
			}
		}
		if (applyFactor)
			return baseline * factor;
		return baseline;
	}
}
