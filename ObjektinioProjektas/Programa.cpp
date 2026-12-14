#include <climits>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#ifndef SANDELIO_FAILAS
#define SANDELIO_FAILAS "sandelis.txt"
#endif

using namespace std;

struct OperacijosRezultatas {
    bool pavyko;
    string pranesimas;

    static OperacijosRezultatas sekme(const string& pranesimas = "")
    {
        return {true, pranesimas};
    }

    static OperacijosRezultatas klaida(const string& pranesimas)
    {
        return {false, pranesimas};
    }
};

struct PrekesSukurimoRezultatas;

class Preke {
public:
    static constexpr int maksimalusKiekis = 1000000;

    static PrekesSukurimoRezultatas sukurti(
        const string& kodas,
        const string& pavadinimas,
        int kiekis = 0);

    const string& kodas() const noexcept { return kodas_; }
    const string& pavadinimas() const noexcept { return pavadinimas_; }
    int kiekis() const noexcept { return kiekis_; }

    OperacijosRezultatas padidintiKieki(int kiekis)
    {
        if (kiekis <= 0) {
            return OperacijosRezultatas::klaida("Kiekis turi buti didesnis uz nuli.");
        }
        if (kiekis > maksimalusKiekis - kiekis_) {
            return OperacijosRezultatas::klaida(
                "Prekes atsargu riba yra " + to_string(maksimalusKiekis) + " vnt.");
        }
        kiekis_ += kiekis;
        return OperacijosRezultatas::sekme();
    }

    OperacijosRezultatas sumazintiKieki(int kiekis)
    {
        if (kiekis <= 0) {
            return OperacijosRezultatas::klaida("Kiekis turi buti didesnis uz nuli.");
        }
        if (kiekis > kiekis_) {
            return OperacijosRezultatas::klaida("Sandelyje nepakanka atsargu.");
        }
        kiekis_ -= kiekis;
        return OperacijosRezultatas::sekme();
    }

private:
    Preke(const string& kodas, const string& pavadinimas, int kiekis)
        : kodas_(kodas), pavadinimas_(pavadinimas), kiekis_(kiekis)
    {
    }

    static bool yraTusciasTarpais(const string& tekstas)
    {
        return tekstas.find_first_not_of(" \t\r\n") == string::npos;
    }

    static OperacijosRezultatas patikrintiDuomenis(
        const string& kodas,
        const string& pavadinimas,
        int kiekis)
    {
        if (yraTusciasTarpais(kodas)) {
            return OperacijosRezultatas::klaida("Prekes kodas negali buti tuscias.");
        }
        if (yraTusciasTarpais(pavadinimas)) {
            return OperacijosRezultatas::klaida("Prekes pavadinimas negali buti tuscias.");
        }
        if (kiekis < 0 || kiekis > maksimalusKiekis) {
            return OperacijosRezultatas::klaida(
                "Prekes kiekis turi buti nuo 0 iki "
                + to_string(maksimalusKiekis) + " vnt.");
        }
        return OperacijosRezultatas::sekme();
    }

    string kodas_;
    string pavadinimas_;
    int kiekis_;
};

struct PrekesSukurimoRezultatas {
    optional<Preke> preke;
    OperacijosRezultatas rezultatas;
};

PrekesSukurimoRezultatas Preke::sukurti(
    const string& kodas,
    const string& pavadinimas,
    int kiekis)
{
    const auto validavimoRezultatas = patikrintiDuomenis(kodas, pavadinimas, kiekis);
    if (!validavimoRezultatas.pavyko) {
        return {nullopt, validavimoRezultatas};
    }
    return {Preke(kodas, pavadinimas, kiekis), OperacijosRezultatas::sekme()};
}

namespace {

string sandelioFailoPavadinimas()
{
    return SANDELIO_FAILAS;
}

template <typename PrekiuSarasas>
auto rastiVietaPagalKoda(PrekiuSarasas& prekes, const string& kodas)
{
    auto vieta = prekes.begin();
    while (vieta != prekes.end() && vieta->kodas() < kodas) {
        ++vieta;
    }
    return vieta;
}

bool paverstiKieki(const string& tekstas, int& kiekis, string& klaidosPranesimas)
{
    if (tekstas.empty()) {
        klaidosPranesimas = "Iveskite sveikaji kieki nuo 0 iki "
            + to_string(Preke::maksimalusKiekis) + ".";
        return false;
    }

    int nuskaitytasKiekis = 0;
    for (const char simbolis : tekstas) {
        if (simbolis < '0' || simbolis > '9') {
            klaidosPranesimas = "Iveskite sveikaji kieki nuo 0 iki "
                + to_string(Preke::maksimalusKiekis) + ".";
            return false;
        }

        const int skaicius = simbolis - '0';
        if (nuskaitytasKiekis > (Preke::maksimalusKiekis - skaicius) / 10) {
            klaidosPranesimas = "Prekes kiekio riba yra "
                + to_string(Preke::maksimalusKiekis) + " vnt.";
            return false;
        }
        nuskaitytasKiekis = nuskaitytasKiekis * 10 + skaicius;
    }

    kiekis = nuskaitytasKiekis;
    return true;
}

} // namespace

class PrekiuSkaitytojas {
public:
    virtual ~PrekiuSkaitytojas() = default;

    virtual vector<Preke> gautiVisas() const = 0;
    virtual const Preke* rastiPagalKoda(const string& kodas) const = 0;
};

class PrekiuRasytojas {
public:
    virtual ~PrekiuRasytojas() = default;

    virtual OperacijosRezultatas prideti(const Preke& preke) = 0;
    virtual OperacijosRezultatas atnaujinti(const Preke& preke) = 0;
};

class PrekiuSinchronizavimas {
public:
    virtual ~PrekiuSinchronizavimas() = default;

    virtual OperacijosRezultatas nuskaityti() = 0;
};

class VektorinePrekiuSaugykla : public PrekiuSkaitytojas, public PrekiuRasytojas {
public:
    vector<Preke> gautiVisas() const override
    {
        return prekes_;
    }

    const Preke* rastiPagalKoda(const string& kodas) const override
    {
        const auto vieta = rastiVietaPagalKoda(prekes_, kodas);
        if (vieta == prekes_.end() || vieta->kodas() != kodas) {
            return nullptr;
        }
        return &*vieta;
    }

    OperacijosRezultatas prideti(const Preke& preke) override
    {
        auto vieta = rastiVietaPagalKoda(prekes_, preke.kodas());
        if (vieta != prekes_.end() && vieta->kodas() == preke.kodas()) {
            return OperacijosRezultatas::klaida(
                "Preke tokiu kodu jau uzregistruota.");
        }

        const auto idetaVieta = prekes_.insert(vieta, preke);
        const auto saugojimoRezultatas = isaugoti();
        if (!saugojimoRezultatas.pavyko) {
            prekes_.erase(idetaVieta);
            return saugojimoRezultatas;
        }
        return OperacijosRezultatas::sekme();
    }

    OperacijosRezultatas atnaujinti(const Preke& preke) override
    {
        auto vieta = rastiVietaPagalKoda(prekes_, preke.kodas());
        if (vieta == prekes_.end() || vieta->kodas() != preke.kodas()) {
            return OperacijosRezultatas::klaida("Preke nerasta.");
        }

        const Preke ankstesnePreke = *vieta;
        *vieta = preke;
        const auto saugojimoRezultatas = isaugoti();
        if (!saugojimoRezultatas.pavyko) {
            *vieta = ankstesnePreke;
            return saugojimoRezultatas;
        }
        return OperacijosRezultatas::sekme();
    }

protected:
    virtual OperacijosRezultatas isaugoti() const = 0;
    vector<Preke> prekes_;
};

class TekstinePrekiuSaugykla final
    : public VektorinePrekiuSaugykla, public PrekiuSinchronizavimas {
public:
    OperacijosRezultatas nuskaityti() override
    {
        const string failoPavadinimas = sandelioFailoPavadinimas();
        ifstream ivedimas(SANDELIO_FAILAS);
        if (!ivedimas) {
            ofstream sukurtiFaila(SANDELIO_FAILAS, ios::app);
            if (!sukurtiFaila) {
                return OperacijosRezultatas::klaida(
                    "Nepavyko atidaryti " + failoPavadinimas + " failo.");
            }
            sukurtiFaila.close();

            ivedimas.clear();
            ivedimas.open(SANDELIO_FAILAS);
            if (!ivedimas) {
                return OperacijosRezultatas::klaida(
                    "Nepavyko perskaityti " + failoPavadinimas + " failo.");
            }
        }

        string antraste;
        if (!getline(ivedimas, antraste)) {
            if (ivedimas.eof() && !ivedimas.bad()) {
                prekes_.clear();
                return OperacijosRezultatas::sekme();
            }
            return OperacijosRezultatas::klaida(
                "Nepavyko perskaityti " + failoPavadinimas + " failo.");
        }
        if (antraste != "Asortimento_sarasas") {
            return OperacijosRezultatas::klaida(
                failoPavadinimas + " failo 1 eilutes antraste neteisinga.");
        }

        vector<Preke> nuskaitytosPrekes;
        string eilute;
        string::size_type eilutesNumeris = 1;
        while (getline(ivedimas, eilute)) {
            ++eilutesNumeris;
            if (eilute.empty()) {
                continue;
            }

            istringstream eilutesSrautas(eilute);
            string kodas;
            string pavadinimas;
            string kiekioTekstas;
            string papildomasTekstas;
            if (!(eilutesSrautas >> quoted(kodas) >> quoted(pavadinimas) >> kiekioTekstas)
                || (eilutesSrautas >> papildomasTekstas)) {
                return OperacijosRezultatas::klaida(
                    "Netaisyklingi duomenys " + failoPavadinimas + " failo eiluteje "
                    + to_string(eilutesNumeris) + ".");
            }

            int kiekis = 0;
            string klaidosPranesimas;
            if (!paverstiKieki(kiekioTekstas, kiekis, klaidosPranesimas)) {
                return OperacijosRezultatas::klaida(
                    "Netaisyklingas kiekis " + failoPavadinimas + " failo eiluteje "
                    + to_string(eilutesNumeris) + ": " + klaidosPranesimas
                    + " Duomenys nepakeisti.");
            }

            const auto sukurimoRezultatas = Preke::sukurti(kodas, pavadinimas, kiekis);
            if (!sukurimoRezultatas.rezultatas.pavyko || !sukurimoRezultatas.preke) {
                return OperacijosRezultatas::klaida(
                    "Netaisyklingi duomenys " + failoPavadinimas + " failo eiluteje "
                    + to_string(eilutesNumeris) + ": "
                    + sukurimoRezultatas.rezultatas.pranesimas + " Duomenys nepakeisti.");
            }

            const Preke& preke = *sukurimoRezultatas.preke;
            auto vieta = rastiVietaPagalKoda(nuskaitytosPrekes, preke.kodas());
            if (vieta != nuskaitytosPrekes.end() && vieta->kodas() == preke.kodas()) {
                return OperacijosRezultatas::klaida(
                    "Pasikartojantis prekes kodas " + failoPavadinimas + " failo eiluteje "
                    + to_string(eilutesNumeris) + ". Duomenys nepakeisti.");
            }
            nuskaitytosPrekes.insert(vieta, preke);
        }
        if (ivedimas.bad()) {
            return OperacijosRezultatas::klaida(
                "Klaida skaitant " + failoPavadinimas + " faila ties "
                + to_string(eilutesNumeris + 1) + " eilute. Duomenys nepakeisti.");
        }

        prekes_ = nuskaitytosPrekes;
        return OperacijosRezultatas::sekme();
    }

protected:
    OperacijosRezultatas isaugoti() const override
    {
        ofstream isvedimas(SANDELIO_FAILAS, ios::trunc);
        if (!isvedimas) {
            return OperacijosRezultatas::klaida(
                "Nepavyko irasyti " + sandelioFailoPavadinimas() + " failo.");
        }

        isvedimas << "Asortimento_sarasas\n";
        for (const auto& preke : prekes_) {
            isvedimas << quoted(preke.kodas()) << ' ' << quoted(preke.pavadinimas()) << ' '
                      << preke.kiekis() << '\n';
        }
        isvedimas.flush();
        if (!isvedimas) {
            return OperacijosRezultatas::klaida(
                "Klaida irasant " + sandelioFailoPavadinimas() + " faila.");
        }
        return OperacijosRezultatas::sekme();
    }
};

class AtmintiesPrekiuSaugykla final
    : public VektorinePrekiuSaugykla, public PrekiuSinchronizavimas {
public:
    OperacijosRezultatas nuskaityti() override
    {
        return OperacijosRezultatas::sekme();
    }

protected:
    OperacijosRezultatas isaugoti() const override
    {
        return OperacijosRezultatas::sekme();
    }
};

struct AtsarguSuvestine {
    vector<Preke>::size_type prekiuRusiuSkaicius;
    int bendrasAtsarguKiekis;
};

class SandelioPaslauga {
public:
    SandelioPaslauga(PrekiuSkaitytojas& skaitytojas, PrekiuRasytojas& rasytojas)
        : skaitytojas_(skaitytojas), rasytojas_(rasytojas)
    {
    }

    OperacijosRezultatas registruotiPreke(const string& kodas, const string& pavadinimas)
    {
        const auto sukurimoRezultatas = Preke::sukurti(kodas, pavadinimas);
        if (!sukurimoRezultatas.rezultatas.pavyko || !sukurimoRezultatas.preke) {
            if (sukurimoRezultatas.rezultatas.pavyko) {
                return OperacijosRezultatas::klaida("Nepavyko sukurti prekes.");
            }
            return sukurimoRezultatas.rezultatas;
        }
        if (skaitytojas_.rastiPagalKoda(kodas) != nullptr) {
            return OperacijosRezultatas::klaida(
                "Preke tokiu kodu jau uzregistruota.");
        }

        const auto saugojimoRezultatas = rasytojas_.prideti(*sukurimoRezultatas.preke);
        if (!saugojimoRezultatas.pavyko) {
            return saugojimoRezultatas;
        }
        return OperacijosRezultatas::sekme("Preke uzregistruota.");
    }

    OperacijosRezultatas papildytiAtsargas(const string& kodas, int kiekis)
    {
        const Preke* esamaPreke = skaitytojas_.rastiPagalKoda(kodas);
        if (esamaPreke == nullptr) {
            return OperacijosRezultatas::klaida("Preke nerasta.");
        }

        Preke atnaujintaPreke = *esamaPreke;
        const auto papildymoRezultatas = atnaujintaPreke.padidintiKieki(kiekis);
        if (!papildymoRezultatas.pavyko) {
            return papildymoRezultatas;
        }

        const auto saugojimoRezultatas = rasytojas_.atnaujinti(atnaujintaPreke);
        if (!saugojimoRezultatas.pavyko) {
            return saugojimoRezultatas;
        }
        return OperacijosRezultatas::sekme("Atsargos papildytos.");
    }

    OperacijosRezultatas nurasytiAtsargas(const string& kodas, int kiekis)
    {
        const Preke* esamaPreke = skaitytojas_.rastiPagalKoda(kodas);
        if (esamaPreke == nullptr) {
            return OperacijosRezultatas::klaida("Preke nerasta.");
        }

        Preke atnaujintaPreke = *esamaPreke;
        const auto nurasymoRezultatas = atnaujintaPreke.sumazintiKieki(kiekis);
        if (!nurasymoRezultatas.pavyko) {
            return nurasymoRezultatas;
        }

        const auto saugojimoRezultatas = rasytojas_.atnaujinti(atnaujintaPreke);
        if (!saugojimoRezultatas.pavyko) {
            return saugojimoRezultatas;
        }
        return OperacijosRezultatas::sekme("Atsargos nurasytos.");
    }

    OperacijosRezultatas sudarytiSuvestine(AtsarguSuvestine& suvestine) const
    {
        const auto visosPrekes = skaitytojas_.gautiVisas();
        int bendrasKiekis = 0;
        for (const auto& preke : visosPrekes) {
            if (preke.kiekis() > INT_MAX - bendrasKiekis) {
                return OperacijosRezultatas::klaida(
                    "Bendras atsargu kiekis virsija int reiksmiu riba.");
            }
            bendrasKiekis += preke.kiekis();
        }

        suvestine = {visosPrekes.size(), bendrasKiekis};
        return OperacijosRezultatas::sekme();
    }

private:
    PrekiuSkaitytojas& skaitytojas_;
    PrekiuRasytojas& rasytojas_;
};

namespace {

string apkarpytiTarpus(string tekstas)
{
    const auto pirmas = tekstas.find_first_not_of(" \t\r\n");
    if (pirmas == string::npos) {
        return {};
    }
    const auto paskutinis = tekstas.find_last_not_of(" \t\r\n");
    return tekstas.substr(pirmas, paskutinis - pirmas + 1);
}

bool nuskaitytiEilute(const string& kvietimas, string& tekstas)
{
    cout << kvietimas;
    if (!getline(cin, tekstas)) {
        return false;
    }
    tekstas = apkarpytiTarpus(tekstas);
    return true;
}

void rodytiRezultata(const OperacijosRezultatas& rezultatas)
{
    if (!rezultatas.pavyko) {
        cout << "Klaida: ";
    }
    cout << rezultatas.pranesimas << '\n';
}

bool atnaujintiPrekiuDuomenis(PrekiuSinchronizavimas& sinchronizavimas)
{
    const auto rezultatas = sinchronizavimas.nuskaityti();
    if (!rezultatas.pavyko) {
        rodytiRezultata(rezultatas);
        return false;
    }
    return true;
}

void rodytiPrekes(const PrekiuSkaitytojas& skaitytojas)
{
    const auto visosPrekes = skaitytojas.gautiVisas();
    if (visosPrekes.empty()) {
        cout << "Prekiu sarasas tuscias.\n";
        return;
    }

    cout << "\nPrekes:\n";
    for (const auto& preke : visosPrekes) {
        cout << "  " << preke.kodas() << " | " << preke.pavadinimas() << " | "
             << preke.kiekis() << " vnt.\n";
    }
}

void paleisti(
    PrekiuSkaitytojas& skaitytojas,
    PrekiuRasytojas& rasytojas,
    PrekiuSinchronizavimas& sinchronizavimas)
{
    SandelioPaslauga paslauga(skaitytojas, rasytojas);
    while (true) {
        cout << "\n=== Sandelio valdymo sistema ===\n"
             << "1. Registruoti preke\n"
             << "2. Perziureti prekes\n"
             << "3. Papildyti atsargas\n"
             << "4. Nurasyti atsargas\n"
             << "5. Atsargu suvestine\n"
             << "0. Iseiti\n"
             << "Pasirinkimas: ";

        string pasirinkimas;
        if (!getline(cin, pasirinkimas)) {
            return;
        }
        pasirinkimas = apkarpytiTarpus(pasirinkimas);
        const char pasirinkimoSimbolis =
            pasirinkimas.size() == 1 ? pasirinkimas[0] : '\0';
        switch (pasirinkimoSimbolis) {
        case '1': {
            string kodas;
            string pavadinimas;
            if (!nuskaitytiEilute("Prekes kodas: ", kodas)
                || !nuskaitytiEilute("Pavadinimas: ", pavadinimas)) {
                return;
            }
            if (!atnaujintiPrekiuDuomenis(sinchronizavimas)) {
                break;
            }
            rodytiRezultata(paslauga.registruotiPreke(kodas, pavadinimas));
            break;
        }
        case '2': {
            if (atnaujintiPrekiuDuomenis(sinchronizavimas)) {
                rodytiPrekes(skaitytojas);
            }
            break;
        }
        case '3':
        case '4': {
            string kodas;
            string kiekioTekstas;
            if (!nuskaitytiEilute("Prekes kodas: ", kodas)
                || !nuskaitytiEilute("Kiekis (vnt.): ", kiekioTekstas)) {
                return;
            }

            int kiekis = 0;
            string klaidosPranesimas;
            if (!paverstiKieki(kiekioTekstas, kiekis, klaidosPranesimas)) {
                rodytiRezultata(OperacijosRezultatas::klaida(klaidosPranesimas));
                break;
            }
            if (!atnaujintiPrekiuDuomenis(sinchronizavimas)) {
                break;
            }

            if (pasirinkimoSimbolis == '3') {
                rodytiRezultata(paslauga.papildytiAtsargas(kodas, kiekis));
            } else {
                rodytiRezultata(paslauga.nurasytiAtsargas(kodas, kiekis));
            }
            break;
        }
        case '5': {
            if (!atnaujintiPrekiuDuomenis(sinchronizavimas)) {
                break;
            }
            AtsarguSuvestine suvestine{};
            const auto rezultatas = paslauga.sudarytiSuvestine(suvestine);
            if (!rezultatas.pavyko) {
                rodytiRezultata(rezultatas);
            } else {
                cout << "Prekiu rusiu: " << suvestine.prekiuRusiuSkaicius
                     << "\nBendras likutis: " << suvestine.bendrasAtsarguKiekis << " vnt.\n";
            }
            break;
        }
        case '0':
            return;
        default:
            cout << "Neteisingas pasirinkimas.\n";
            break;
        }
    }
}

} // namespace

int main()
{
    cout << "\n=== Pasirinkite duomenu saugojimo buda ===\n"
         << "1. Failas: " << sandelioFailoPavadinimas() << '\n'
         << "2. Tik atmintis (duomenys issaugomi tik iki programos pabaigos)\n"
         << "Pasirinkimas: ";

    string pasirinkimas;
    if (!getline(cin, pasirinkimas)) {
        return 0;
    }
    pasirinkimas = apkarpytiTarpus(pasirinkimas);
    const char pasirinkimoSimbolis =
        pasirinkimas.size() == 1 ? pasirinkimas[0] : '\0';

    switch (pasirinkimoSimbolis) {
    case '1': {
        TekstinePrekiuSaugykla prekiuSaugykla;
        const auto nuskaitymoRezultatas = prekiuSaugykla.nuskaityti();
        if (!nuskaitymoRezultatas.pavyko) {
            rodytiRezultata(nuskaitymoRezultatas);
            return 1;
        }
        paleisti(prekiuSaugykla, prekiuSaugykla, prekiuSaugykla);
        return 0;
    }
    case '2': {
        AtmintiesPrekiuSaugykla prekiuSaugykla;
        paleisti(prekiuSaugykla, prekiuSaugykla, prekiuSaugykla);
        return 0;
    }
    default:
        cout << "Neteisingas saugyklos pasirinkimas.\n";
        return 1;
    }
}
