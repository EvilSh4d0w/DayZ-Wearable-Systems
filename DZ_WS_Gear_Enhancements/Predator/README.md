# Predator: ABC- und BIO-Schutz

Experimenteller Bestandteil der gemeinsamen PBO `DZ_WS_Gear_Enhancements` für `YRTSK_Predator_FREE`. Die Originalmods bleiben unverändert. Die PBO benötigt `YRTSK_Predator_FREE`, `YRTSK_Cyber_Cat_Main`, `YRTSK_DESTINY_Pack`, `YRTSK_DEST_Pack_4_Main`, `YRTSK_DEST_Eidolon_Main`, `YRTSK_ItemPack_Main` und `YRTSK_Jetpack_Main`; die Jetpack-Skripte benötigen zusätzlich Community Framework. Clients und Server benötigen denselben Modstand.

Der Schutz setzt die sechs unveränderten Predator-Klassen in ihren jeweiligen Ausrüstungsplätzen voraus: Helm, Torso, Hose, Handschuhe, Stiefel und Rucksack. Keines dieser Teile darf ruiniert sein. Zusätzliche Ausrüstung zählt nicht zur Setprüfung.

Jedes dieser sechs Setteile ist unabhängig von den übrigen als trocken konfiguriert, auch bei Regen und Eintauchen. Das betrifft die Setteile selbst, nicht automatisch sonstige Kleidung oder Gegenstände im Inventar. Dieser neue Stand ist noch nicht im Spiel geprüft.

Der Helm hat einen zusätzlichen Platz für eine 9V-Batterie; der vorhandene NVG-Platz bleibt erhalten. Der zusätzliche Batterieplatz versorgt derzeit keine Funktion. Das separate Nachtsichtgerät verwendet weiterhin seine eigene Batterie.

Am Rucksack ist ein einzelner Klimabatterieplatz für eine Vanilla-9V-, Autobatterie, YRTSK-ItemPack-Batterie oder YRTSK-Jetpack-Batterie vorgesehen. Die Einbindung ist Teil der gemeinsamen PBO.

Die experimentelle Klimaregelung arbeitet automatisch und ausschließlich serverseitig, solange das vollständige, intakte Set getragen wird und die Rucksackbatterie Ladung hat. Sie beeinflusst DayZs Wärmeempfinden vor dessen Berechnung und soll je nach Bedarf heizen oder kühlen. Der Verbrauch liegt bei voller Leistung bei 50 Energieeinheiten in 30 Minuten und im Sensor-Leerlauf bei 1 % davon; dazwischen wird er anhand des Wärmebedarfs skaliert. Für die Jetpack-Batterie wird ein Mengenpunkt als eine Energieeinheit behandelt. Die gewünschten KCG-Batterien `KCG_T_Battery9V` und `KCG_T_Battery9V_Super` sind noch nicht angebunden; ihre Mod-Konfiguration und Energieverwaltung müssen dafür zunächst ermittelt werden.

Die experimentellen Kontrast-, Wärmebild- und UV-Sichtmodi wurden entfernt, da sie die gewünschten Vorlagen nicht ausreichend trafen. Die ursprüngliche Nachtsicht des Originalsets bleibt unverändert.

Am Rucksack sind zwei ABC- und ein BIO-Filterplatz vorgesehen. Ein brauchbarer Filter im jeweiligen System genügt. Die ABC-Filter werden in Reihenfolge verbraucht: in Giftgas mit 0,3 Einheiten pro Sekunde, entsprechend der Vanilla-Gasmaske in einer Gaszone. Der BIO-Filter verbraucht vorläufig eine Einheit je infektiösem luftübertragenem Kontakt; dieser Wert ist noch nicht ausbalanciert. Außerhalb solcher Kontakte verbraucht das Modul keinen BIO-Filter.

Die gemeinsame PBO ermöglicht `YRTSK_ItemPack_GasFilter` an beiden ABC-Plätzen; für den BIO-Platz bleibt er ausgeschlossen. Der Filter behält seine Kapazität von 300 Einheiten und seinen eigenen Verschleißwert. Ein voller Filter hält bei gleicher ABC-Verbrauchsrate daher ungefähr doppelt so lange wie ein voller Vanilla-Filter mit 150 Einheiten.

ABC-Schutz verhindert das Einatmen von Giftgas und neue gasbedingte Blutungsquellen, schützt aber nicht vor dem Eintritt durch bereits offene Blutungen. BIO-Schutz betrifft luftübertragene Erreger, nicht sämtliche Infektionswege, und heilt keine Infektionen. Beide Systeme sind unabhängig und benötigen vorerst keinen Strom.

Ein Schutz vor Strahlung oder vor Gefahren aus anderen Mods ist noch nicht implementiert.

Der ursprüngliche biologische und chemische Schutzwert der Predator-Handschuhe wird durch dieses Modul entfernt, damit er nicht unabhängig vom vollständigen Set wirkt. Andere Ausrüstung behält ihre eigene Schutzlogik.

**Teststand:** Auf einem isolierten DayZ-Server 1.30.164423 bestanden vor Entfernung der Sichtmodi 22 gezielte Prüfungen der ItemPack-Integration; zuvor bestanden 28 Prüfungen der ursprünglichen Schutzlogik. Mit der gemeinsamen PBO wurden Filterplätze sowie Annahme und Verbrauch der ItemPack- und Jetpack-Batterien erneut serverseitig geprüft. Bei einem separaten Servertest ließen sich eine `Battery9V` und ein `NVGoggles` gleichzeitig am getragenen Predator-Helm anbringen; die Setprüfung blieb dabei gültig. Im Client-Test waren laut Rückmeldung Batterie und Filter sichtbar und entnehmbar; der YRTSK-Filter ließ sich erwartungsgemäß nicht am BIO-Platz anbringen. Giftgas und BIO-Übertragung wurden dabei nicht getestet. Die automatische Klimaregelung und der Nässeschutz wurden noch nicht im Spiel getestet. Vor einem Einsatz auf UDR sind insbesondere Energieverbrauch, leere und entfernte Batterien, Setverlust, Heiz- und Kühlverhalten, Fahrzeuge, Inventar und Modkompatibilität sowie ABC-/BIO-Schutz, Client-Synchronisierung und Neustart zu prüfen.
