class DZ_WS_PredatorVisualPart
{
	static const string WARM = "DZ_WS_Gear_Enhancements\\Predator\\Data\\Vision\\PredatorWarm.rvmat";
	static const string COOLING = "DZ_WS_Gear_Enhancements\\Predator\\Data\\Vision\\PredatorCooling.rvmat";
	static const string COOL = "DZ_WS_Gear_Enhancements\\Predator\\Data\\Vision\\PredatorCool.rvmat";
	static const string FLIR_WARM = "DZ_WS_Gear_Enhancements\\Predator\\Data\\Vision\\PredatorFLIRWarm.rvmat";
	static const string FLIR_COOLING = "DZ_WS_Gear_Enhancements\\Predator\\Data\\Vision\\PredatorFLIRCooling.rvmat";
	static const string FLIR_COOL = "DZ_WS_Gear_Enhancements\\Predator\\Data\\Vision\\PredatorFLIRCool.rvmat";
	static const string TEXTURE = "#(argb,8,8,3)color(1,1,1,1,CO)";
	static const bool EXPERIMENTAL_CLOAK_UNKNOWN_ORIGINALS = true;
	static const bool EXPERIMENTAL_CLOAK_INVISIBLE_FALLBACK = false;
	static const bool EXPERIMENTAL_CLOAK_MATERIAL_DIAGNOSTIC = true;
	protected static ref set<string> m_ReportedTypes;
	protected static ref set<string> m_UnverifiedRestoreTypes;
	protected static ref set<string> m_FallbackReportedTypes;

	EntityAI m_Entity;
	string m_AppliedMaterial;
	string m_AppliedTexture;
	ref array<string> m_Materials = new array<string>;
	ref array<string> m_Textures = new array<string>;
	ref array<string> m_ObservedMaterials = new array<string>;
	ref array<string> m_ObservedTextures = new array<string>;
	ref array<bool> m_MaterialOwned = new array<bool>;
	ref array<bool> m_TextureOwned = new array<bool>;
	protected bool m_InvisibilityFallback;
	protected bool m_FallbackOwned;
	protected bool m_IsCloakPart;
	protected ref set<string> m_ReportedCloakMaterials;
	protected ref set<string> m_ReportedCloakTextures;

	void DZ_WS_PredatorVisualPart(EntityAI entity, string material, bool preserveTexture, string texture = TEXTURE, bool requireOriginals = false, string fallbackSelection = "", string fallbackMaterial = "", string fallbackTexture = "", bool forceInvisible = false)
	{
		m_Entity = entity;
		m_AppliedMaterial = material;
		m_AppliedTexture = texture;
		m_IsCloakPart = requireOriginals;
		if (forceInvisible)
		{
			m_InvisibilityFallback = true;
			RefreshInvisibilityFallback();
			return;
		}
		TStringArray selections = entity.GetHiddenSelections();
		if (requireOriginals && (!selections || selections.Count() == 0))
		{
			string configRoot;
			if (Weapon_Base.Cast(entity))
				configRoot = "CfgWeapons ";
			else if (Magazine.Cast(entity))
				configRoot = "CfgMagazines ";
			if (configRoot != "")
			{
				selections = new TStringArray;
				GetGame().ConfigGetTextArray(configRoot + entity.GetType() + " hiddenSelections", selections);
				if (selections.Count() == 0)
					ReportUnsupported(entity);
			}
		}
		if (!selections || selections.Count() == 0)
		{
			bool isFallbackItem = ItemBase.Cast(entity) || Weapon_Base.Cast(entity) || Magazine.Cast(entity);
			bool isPlayerOrHead = PlayerBase.Cast(entity) || Head_Default.Cast(entity);
			if (requireOriginals && EXPERIMENTAL_CLOAK_INVISIBLE_FALLBACK && isFallbackItem && !isPlayerOrHead)
			{
				m_InvisibilityFallback = true;
				RefreshInvisibilityFallback();
			}
			return;
		}

		for (int i = 0; i < selections.Count(); i++)
		{
			string previousMaterial = entity.GetObjectMaterial(i);
			string previousTexture = entity.GetObjectTexture(i);
			if (selections[i] == fallbackSelection && fallbackSelection != "")
			{
				if (previousMaterial == "")
					previousMaterial = fallbackMaterial;
				if (previousTexture == "")
					previousTexture = fallbackTexture;
			}
			m_Materials.Insert(previousMaterial);
			m_Textures.Insert(previousTexture);
			if (requireOriginals)
			{
				bool partialMaterialOwned;
				bool partialTextureOwned;
				if (EXPERIMENTAL_CLOAK_UNKNOWN_ORIGINALS && (previousMaterial == "" || (!preserveTexture && previousTexture == "")))
					ReportUnverifiedRestore(entity);
				if (previousMaterial != "" || EXPERIMENTAL_CLOAK_UNKNOWN_ORIGINALS)
				{
					entity.SetObjectMaterial(i, material);
					string partialMaterial = entity.GetObjectMaterial(i);
					partialMaterialOwned = partialMaterial != "" && partialMaterial != previousMaterial;
					if (partialMaterialOwned)
						ReportCloakMaterial(i, material, partialMaterial);
					if (!partialMaterialOwned)
					{
						entity.SetObjectMaterial(i, previousMaterial);
						ReportUnsupported(entity);
					}
				}
				else
					ReportUnsupported(entity);
				if (!preserveTexture && (previousTexture != "" || EXPERIMENTAL_CLOAK_UNKNOWN_ORIGINALS))
				{
					entity.SetObjectTexture(i, texture);
					string partialTexture = entity.GetObjectTexture(i);
					partialTextureOwned = partialTexture != "" && partialTexture != previousTexture;
					if (!partialTextureOwned)
					{
						entity.SetObjectTexture(i, previousTexture);
						ReportUnsupported(entity);
					}
				}
				else if (!preserveTexture)
					ReportUnsupported(entity);
				m_ObservedMaterials.Insert(entity.GetObjectMaterial(i));
				m_ObservedTextures.Insert(entity.GetObjectTexture(i));
				m_MaterialOwned.Insert(partialMaterialOwned);
				m_TextureOwned.Insert(partialTextureOwned);
				continue;
			}
			entity.SetObjectMaterial(i, material);
			if (!preserveTexture)
				entity.SetObjectTexture(i, texture);
			string appliedMaterial = entity.GetObjectMaterial(i);
			string appliedTexture = entity.GetObjectTexture(i);
			bool materialOwned = appliedMaterial != "" && appliedMaterial != previousMaterial;
			bool textureOwned = !preserveTexture && appliedTexture != "" && appliedTexture != previousTexture;
			if (!materialOwned || (!preserveTexture && !textureOwned))
			{
				entity.SetObjectMaterial(i, previousMaterial);
				if (!preserveTexture)
					entity.SetObjectTexture(i, previousTexture);
				materialOwned = false;
				textureOwned = false;
				ReportUnsupported(entity);
			}
			m_ObservedMaterials.Insert(appliedMaterial);
			m_ObservedTextures.Insert(appliedTexture);
			m_MaterialOwned.Insert(materialOwned);
			m_TextureOwned.Insert(textureOwned);
		}
	}

	protected void ReportCloakMaterial(int selection, string requested, string observed)
	{
		if (!EXPERIMENTAL_CLOAK_MATERIAL_DIAGNOSTIC || !m_IsCloakPart || !PlayerBase.Cast(m_Entity))
			return;
		if (!m_ReportedCloakMaterials)
			m_ReportedCloakMaterials = new set<string>;
		if (m_ReportedCloakMaterials.Find(requested) != -1)
			return;
		m_ReportedCloakMaterials.Insert(requested);
		bool localPlayer = m_Entity == GetGame().GetPlayer();
		Print(string.Format("[DZ_WS_Predator] Cloak material diagnostic: local=%1 selection=%2 requested=%3 observed=%4", localPlayer, selection, requested, observed));
	}

	protected static void ReportUnsupported(EntityAI entity)
	{
		if (!m_ReportedTypes)
			m_ReportedTypes = new set<string>;
		if (m_ReportedTypes.Find(entity.GetType()) != -1)
			return;
		m_ReportedTypes.Insert(entity.GetType());
		Error("[DZ_WS_Predator] Cannot track visual override on " + entity.GetType());
	}

	protected void ReportCloakTexture(int selection, string requested, string observed)
	{
		if (!EXPERIMENTAL_CLOAK_MATERIAL_DIAGNOSTIC || !m_IsCloakPart || !PlayerBase.Cast(m_Entity))
			return;
		if (!m_ReportedCloakTextures)
			m_ReportedCloakTextures = new set<string>;
		if (m_ReportedCloakTextures.Find(requested) != -1)
			return;
		m_ReportedCloakTextures.Insert(requested);
		Print(string.Format("[DZ_WS_Predator] Cloak texture diagnostic: local=%1 selection=%2 requested=%3 observed=%4", m_Entity == GetGame().GetPlayer(), selection, requested, observed));
	}

	protected static void ReportUnverifiedRestore(EntityAI entity)
	{
		if (!m_UnverifiedRestoreTypes)
			m_UnverifiedRestoreTypes = new set<string>;
		if (m_UnverifiedRestoreTypes.Find(entity.GetType()) != -1)
			return;
		m_UnverifiedRestoreTypes.Insert(entity.GetType());
		Print("[DZ_WS_Predator] Experimental cloak: original value unavailable on " + entity.GetType() + "; restoration is unverified");
	}

	protected void RefreshInvisibilityFallback()
	{
		if (!m_InvisibilityFallback || !m_Entity || m_Entity.ToDelete() || !m_Entity.IsFlagSet(EntityFlags.VISIBLE))
			return;

		m_Entity.SetInvisible(true);
		m_Entity.OnInvisibleSet(true);
		m_FallbackOwned = !m_Entity.IsFlagSet(EntityFlags.VISIBLE);
		if (!m_FallbackOwned)
		{
			ReportUnsupported(m_Entity);
			return;
		}

		if (!m_FallbackReportedTypes)
			m_FallbackReportedTypes = new set<string>;
		if (m_FallbackReportedTypes.Find(m_Entity.GetType()) == -1)
		{
			m_FallbackReportedTypes.Insert(m_Entity.GetType());
			Print("[DZ_WS_Predator] Experimental invisibility fallback applied to " + m_Entity.GetType());
		}
	}

	void ReassertOwnedInvisibility()
	{
		if (!m_InvisibilityFallback || !m_FallbackOwned || !m_Entity || m_Entity.ToDelete())
			return;

		bool wasVisible = m_Entity.IsFlagSet(EntityFlags.VISIBLE);
		m_Entity.SetInvisible(true);
		if (wasVisible)
			m_Entity.OnInvisibleSet(true);
		if (m_Entity.IsFlagSet(EntityFlags.VISIBLE))
			ReportUnsupported(m_Entity);
	}

	void SetMaterial(string material)
	{
		if (!m_Entity || m_Entity.ToDelete() || material == m_AppliedMaterial)
			return;
		for (int i = 0; i < m_Materials.Count(); i++)
		{
			if (m_MaterialOwned[i] && m_Entity.GetObjectMaterial(i) == m_ObservedMaterials[i])
			{
				m_Entity.SetObjectMaterial(i, material);
				string observed = m_Entity.GetObjectMaterial(i);
				if (observed != "" && observed != m_ObservedMaterials[i])
				{
					m_ObservedMaterials[i] = observed;
					ReportCloakMaterial(i, material, observed);
				}
				else
				{
					m_Entity.SetObjectMaterial(i, m_Materials[i]);
					m_MaterialOwned[i] = false;
					ReportUnsupported(m_Entity);
				}
			}
		}
		m_AppliedMaterial = material;
	}

	void SetTexture(string texture)
	{
		if (!m_Entity || m_Entity.ToDelete() || texture == m_AppliedTexture)
			return;
		for (int i = 0; i < m_Textures.Count(); i++)
		{
			if (m_TextureOwned[i] && m_Entity.GetObjectTexture(i) == m_ObservedTextures[i])
			{
				m_Entity.SetObjectTexture(i, texture);
				string observed = m_Entity.GetObjectTexture(i);
				if (observed != "" && observed != m_ObservedTextures[i])
				{
					m_ObservedTextures[i] = observed;
					ReportCloakTexture(i, texture, observed);
				}
				else
				{
					m_Entity.SetObjectTexture(i, m_Textures[i]);
					m_TextureOwned[i] = false;
					ReportUnsupported(m_Entity);
				}
			}
		}
		m_AppliedTexture = texture;
	}

	void RefreshCloak()
	{
		if (!m_Entity || m_Entity.ToDelete())
			return;

		RefreshInvisibilityFallback();
		for (int i = 0; i < m_Materials.Count(); i++)
		{
			if (m_MaterialOwned[i] && m_Entity.GetObjectMaterial(i) == m_Materials[i] && m_ObservedMaterials[i] != m_Materials[i])
			{
				m_Entity.SetObjectMaterial(i, m_AppliedMaterial);
				string appliedMaterial = m_Entity.GetObjectMaterial(i);
				if (appliedMaterial != "" && appliedMaterial != m_Materials[i])
					m_ObservedMaterials[i] = appliedMaterial;
				else
				{
					m_Entity.SetObjectMaterial(i, m_Materials[i]);
					m_MaterialOwned[i] = false;
					ReportUnsupported(m_Entity);
				}
			}
			if (m_TextureOwned[i] && m_Entity.GetObjectTexture(i) == m_Textures[i] && m_ObservedTextures[i] != m_Textures[i])
			{
				m_Entity.SetObjectTexture(i, m_AppliedTexture);
				string appliedTexture = m_Entity.GetObjectTexture(i);
				if (appliedTexture != "" && appliedTexture != m_Textures[i])
					m_ObservedTextures[i] = appliedTexture;
				else
				{
					m_Entity.SetObjectTexture(i, m_Textures[i]);
					m_TextureOwned[i] = false;
					ReportUnsupported(m_Entity);
				}
			}
		}
	}

	void Restore()
	{
		if (!m_Entity || m_Entity.ToDelete())
			return;

		if (m_FallbackOwned && !m_Entity.IsFlagSet(EntityFlags.VISIBLE))
		{
			m_Entity.SetInvisible(false);
			m_Entity.OnInvisibleSet(false);
		}
		m_FallbackOwned = false;
		for (int i = 0; i < m_Materials.Count(); i++)
		{
			if (m_MaterialOwned[i] && m_Entity.GetObjectMaterial(i) == m_ObservedMaterials[i])
				m_Entity.SetObjectMaterial(i, m_Materials[i]);
			if (m_TextureOwned[i] && m_Entity.GetObjectTexture(i) == m_ObservedTextures[i])
				m_Entity.SetObjectTexture(i, m_Textures[i]);
		}
	}
}

class DZ_WS_PredatorTrackedTarget
{
	Object m_Target;
	vector m_LastPosition;
	int m_LastMotion;
	int m_DeathTime;
	bool m_ObservedAlive;
	bool m_HasPosition;

	void DZ_WS_PredatorTrackedTarget(Object target)
	{
		m_Target = target;
		m_ObservedAlive = target.IsAlive();
	}

	void SampleMovement(int now)
	{
		vector position = m_Target.GetPosition();
		if (m_HasPosition && vector.Distance(position, m_LastPosition) >= 0.1)
			m_LastMotion = now;
		m_LastPosition = position;
		m_HasPosition = true;
	}

	bool IsMoving(int now)
	{
		return m_LastMotion > 0 && now - m_LastMotion <= 800;
	}

	void CollectVisuals(array<EntityAI> visuals, array<string> materials, string material, bool thermal)
	{
		if (thermal)
		{
			EntityAI body = EntityAI.Cast(m_Target);
			if (body && !body.ToDelete() && visuals.Find(body) == -1)
			{
				visuals.Insert(body);
				materials.Insert(material);
			}
			PlayerBase thermalPlayer = PlayerBase.Cast(m_Target);
			if (thermalPlayer && thermalPlayer.m_CharactersHead && visuals.Find(thermalPlayer.m_CharactersHead) == -1)
			{
				visuals.Insert(thermalPlayer.m_CharactersHead);
				materials.Insert(material);
			}
			return;
		}
		CollectParts(EntityAI.Cast(m_Target), visuals, materials, material);
		PlayerBase player = PlayerBase.Cast(m_Target);
		if (player)
			CollectParts(player.GetEntityInHands(), visuals, materials, material);
	}

	protected void CollectParts(EntityAI entity, array<EntityAI> visuals, array<string> materials, string material)
	{
		if (!entity || entity.ToDelete() || visuals.Find(entity) != -1)
			return;
		visuals.Insert(entity);
		materials.Insert(material);
		GameInventory inventory = entity.GetInventory();
		if (!inventory)
			return;
		for (int i = 0; i < inventory.AttachmentCount(); i++)
			CollectParts(inventory.GetAttachmentFromIndex(i), visuals, materials, material);
	}
}

class DZ_WS_PredatorTargets
{
	static const float RANGE = 100;
	static const int MAX_TARGETS = 20;
	protected ref array<ref DZ_WS_PredatorTrackedTarget> m_Tracked = new array<ref DZ_WS_PredatorTrackedTarget>;
	protected ref array<ref DZ_WS_PredatorVisualPart> m_Parts = new array<ref DZ_WS_PredatorVisualPart>;
	protected ref array<Object> m_MotionTargets = new array<Object>;
	protected float m_ScanTimer;
	protected int m_Mode = DZ_WS_PredatorVisionMode.OFF;

	void Update(PlayerBase viewer, int mode, float delta)
	{
		if (mode != DZ_WS_PredatorVisionMode.THERMAL && mode != DZ_WS_PredatorVisionMode.HUNT && mode != DZ_WS_PredatorVisionMode.MOTION && mode != DZ_WS_PredatorVisionMode.TRAIL)
		{
			Clear();
			return;
		}
		if (m_Mode != mode)
		{
			Clear();
			m_Mode = mode;
		}
		m_ScanTimer += delta;
		if (m_ScanTimer >= 0.3)
		{
			m_ScanTimer = 0;
			Scan(viewer);
		}

		int now = GetGame().GetTime();
		m_MotionTargets.Clear();
		array<EntityAI> visuals = new array<EntityAI>;
		array<string> materials = new array<string>;
		for (int i = m_Tracked.Count() - 1; i >= 0; i--)
		{
			DZ_WS_PredatorTrackedTarget tracked = m_Tracked[i];
			if (!tracked.m_Target || tracked.m_Target.ToDelete())
			{
				m_Tracked.Remove(i);
				continue;
			}
			if (IsDeadTarget(tracked.m_Target))
			{
				if ((mode != DZ_WS_PredatorVisionMode.THERMAL || !tracked.m_ObservedAlive) && mode != DZ_WS_PredatorVisionMode.TRAIL)
				{
					m_Tracked.Remove(i);
					continue;
				}
				if (tracked.m_DeathTime == 0)
					tracked.m_DeathTime = now;
				if (now - tracked.m_DeathTime >= 120000)
				{
					if (mode != DZ_WS_PredatorVisionMode.TRAIL)
						m_Tracked.Remove(i);
					continue;
				}
			}
			bool selected = mode != DZ_WS_PredatorVisionMode.MOTION || tracked.IsMoving(now);
			if (selected && HasClearSight(viewer, tracked.m_Target))
			{
				if (mode == DZ_WS_PredatorVisionMode.MOTION)
				{
					m_MotionTargets.Insert(tracked.m_Target);
					continue;
				}
				bool flir = mode == DZ_WS_PredatorVisionMode.THERMAL || mode == DZ_WS_PredatorVisionMode.TRAIL;
				string material = DZ_WS_PredatorVisualPart.WARM;
				if (flir)
				{
					material = DZ_WS_PredatorVisualPart.FLIR_WARM;
					if (tracked.m_DeathTime > 0 && now - tracked.m_DeathTime >= 60000)
						material = DZ_WS_PredatorVisualPart.FLIR_COOL;
					else if (tracked.m_DeathTime > 0 && now - tracked.m_DeathTime >= 30000)
						material = DZ_WS_PredatorVisualPart.FLIR_COOLING;
				}
				tracked.CollectVisuals(visuals, materials, material, flir);
			}
		}
		UpdateParts(visuals, materials, mode == DZ_WS_PredatorVisionMode.TRAIL);
	}

	protected void UpdateParts(array<EntityAI> visuals, array<string> materials, bool preserveTexture)
	{
		for (int i = m_Parts.Count() - 1; i >= 0; i--)
		{
			if (!m_Parts[i].m_Entity || visuals.Find(m_Parts[i].m_Entity) == -1)
			{
				m_Parts[i].Restore();
				m_Parts.Remove(i);
			}
		}
		for (int index = 0; index < visuals.Count(); index++)
		{
			bool found = false;
			foreach (DZ_WS_PredatorVisualPart part: m_Parts)
			{
				if (part.m_Entity == visuals[index])
				{
					found = true;
					part.SetMaterial(materials[index]);
					break;
				}
			}
			if (!found)
				m_Parts.Insert(new DZ_WS_PredatorVisualPart(visuals[index], materials[index], preserveTexture));
		}
	}

	protected void Scan(PlayerBase viewer)
	{
		array<Object> objects = new array<Object>;
		array<CargoBase> cargo = new array<CargoBase>;
		GetGame().GetObjectsAtPosition3D(GetGame().GetCurrentCameraPosition(), RANGE, objects, cargo);
		array<Object> candidates = new array<Object>;
		int now = GetGame().GetTime();
		foreach (Object object: objects)
		{
			if (candidates.Count() >= MAX_TARGETS)
				break;
			DZ_WS_PredatorTrackedTarget tracked = Find(object);
			if (!IsCandidate(object, viewer) && (!tracked || !CanKeepDead(tracked, now)))
				continue;
			candidates.Insert(object);
			if (!tracked)
			{
				tracked = new DZ_WS_PredatorTrackedTarget(object);
				m_Tracked.Insert(tracked);
			}
			tracked.SampleMovement(now);
		}
		for (int i = m_Tracked.Count() - 1; i >= 0; i--)
		{
			if (candidates.Find(m_Tracked[i].m_Target) == -1)
			{
				m_Tracked.Remove(i);
			}
		}
	}

	protected bool CanKeepDead(DZ_WS_PredatorTrackedTarget tracked, int now)
	{
		if (m_Mode != DZ_WS_PredatorVisionMode.THERMAL || !tracked.m_ObservedAlive || !tracked.m_Target || tracked.m_Target.IsAlive())
			return false;
		return tracked.m_DeathTime == 0 || now - tracked.m_DeathTime < 120000;
	}

	protected bool IsCandidate(Object object, PlayerBase viewer)
	{
		if (!object || object == viewer || object.ToDelete())
			return false;
		if (m_Mode == DZ_WS_PredatorVisionMode.TRAIL)
			return AnimalBase.Cast(object) != null || IsGroundCarcass(object) || (!object.IsAlive() && (PlayerBase.Cast(object) != null || ZombieBase.Cast(object) != null));
		if (!object.IsAlive())
			return false;
		if (m_Mode == DZ_WS_PredatorVisionMode.HUNT)
			return ZombieBase.Cast(object) != null || AnimalBase.Cast(object) != null;
		return PlayerBase.Cast(object) != null || ZombieBase.Cast(object) != null || AnimalBase.Cast(object) != null;
	}

	protected bool IsDeadTarget(Object object)
	{
		return !object.IsAlive() || IsGroundCarcass(object);
	}

	protected bool IsGroundCarcass(Object object)
	{
		EntityAI entity = EntityAI.Cast(object);
		if (!entity || entity.GetHierarchyParent())
			return false;
		return DeadChicken_ColorBase.Cast(object) != null || DeadRabbit.Cast(object) != null || DeadFox.Cast(object) != null || DeadLizard.Cast(object) != null;
	}

	protected DZ_WS_PredatorTrackedTarget Find(Object object)
	{
		foreach (DZ_WS_PredatorTrackedTarget tracked: m_Tracked)
		{
			if (tracked.m_Target == object)
				return tracked;
		}
		return null;
	}

	protected bool HasClearSight(PlayerBase viewer, Object target)
	{
		vector from = GetGame().GetCurrentCameraPosition();
		vector to = target.GetPosition() + "0 1 0";
		PlayerBase player = PlayerBase.Cast(target);
		if (player)
		{
			int bone = player.GetBoneIndexByName("spine3");
			if (bone >= 0)
				to = player.GetBonePositionWS(bone);
		}
		DayZCreatureAI creature = DayZCreatureAI.Cast(target);
		if (creature)
		{
			int creatureBone = creature.GetBoneIndexByName("spine3");
			if (creatureBone >= 0)
				to = creature.GetBonePositionWS(creatureBone);
		}
		if (vector.Distance(from, to) > RANGE)
			return false;
		vector contact;
		vector normal;
		int component;
		return !DayZPhysics.RaycastRV(from, to, contact, normal, component, null, target, viewer, false, false, ObjIntersectView);
	}

	array<Object> GetMotionTargets()
	{
		return m_MotionTargets;
	}

	void Clear()
	{
		foreach (DZ_WS_PredatorVisualPart part: m_Parts)
			part.Restore();
		m_Parts.Clear();
		m_Tracked.Clear();
		m_MotionTargets.Clear();
		m_ScanTimer = 0;
		m_Mode = DZ_WS_PredatorVisionMode.OFF;
	}
}
