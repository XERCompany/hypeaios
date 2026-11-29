#include "kernel/lang/i18ndatabase.h"

namespace hype::lang {

    constexpr hcpp::u16 N = static_cast<hcpp::u16>(Msg::Count);

    const char* const i18n_table_en[N + 1] = {
        "Tip: talk is cheap, show me the code — Linus Torvalds",
        "Tip: premature optimization is the root of all evil — Knuth",
        "Tip: the best error message is the one never shown",
        "Tip: machines should think, people should dream — HypeAI",
        "Tip: first solve the problem, then write the code — John Johnson",
        "Tip: intelligence is the ability to adapt to change — Hawking",
        "Tip: every great system starts with a boot sector",
        "Tip: simplicity is prerequisite for reliability — Dijkstra",
        "Next",
        "Back",
        "Finish",
        "Skip",
        "Sign in",
        "Enter PIN",
        "Restart",
        "Power off",
        nullptr,
    };

    const char* const i18n_table_ru[N + 1] = {
        "Совет: болтун — находка для шпиона; код — для пользователя",
        "Совет: преждевременная оптимизация — корень всех зол — Кнут",
        "Совет: лучшее сообщение об ошибке — то, которое не показано",
        "Совет: машины должны думать, люди — мечтать — HypeAI",
        "Совет: сначала решите задачу, затем пишите код — Джонсон",
        "Совет: интеллект — способность адаптироваться к переменам — Хокинг",
        "Совет: каждая великая система начинается с загрузочного сектора",
        "Совет: простота — залог надёжности — Дейкстра",
        "Далее",
        "Назад",
        "Готово",
        "Пропустить",
        "Войти",
        "Введите PIN",
        "Перезагрузка",
        "Выключение",
        nullptr,
    };

    const char* const i18n_table_de[N + 1] = {
        "Tipp: erst das Problem lösen, dann den Code schreiben",
        "Tipp: verfrühte Optimierung ist die Wurzel allen Übels — Knuth",
        "Tipp: die beste Fehlermeldung ist die, die nie erscheint",
        "Tipp: Maschinen sollen denken, Menschen träumen — HypeAI",
        nullptr, nullptr, nullptr, nullptr,
        "Weiter",
        "Zurück",
        "Fertig",
        "Überspringen",
        "Anmelden",
        "PIN eingeben",
        "Neustart",
        "Ausschalten",
        nullptr,
    };

    const char* const i18n_table_fr[N + 1] = {
        "Astuce : résolvez d'abord le problème, puis écrivez le code",
        "Astuce : l'optimisation prématurée est la racine de tous les maux",
        "Astuce : le meilleur message d'erreur ne s'affiche jamais",
        "Astuce : les machines pensent, les humains rêvent — HypeAI",
        nullptr, nullptr, nullptr, nullptr,
        "Suivant",
        "Retour",
        "Terminer",
        "Ignorer",
        "Se connecter",
        "Saisir le PIN",
        "Redémarrer",
        "Éteindre",
        nullptr,
    };

    const char* const i18n_table_es[N + 1] = {
        "Consejo: primero resuelve el problema, luego escribe el código",
        "Consejo: la optimización prematura es la raíz de todo mal — Knuth",
        "Consejo: el mejor mensaje de error es el que nunca se muestra",
        "Consejo: las máquinas piensan, las personas sueñan — HypeAI",
        nullptr, nullptr, nullptr, nullptr,
        "Siguiente",
        "Atrás",
        "Finalizar",
        "Omitir",
        "Iniciar sesión",
        "Introducir PIN",
        "Reiniciar",
        "Apagar",
        nullptr,
    };

    const char* const i18n_table_pt[N + 1] = {
        "Dica: primeiro resolva o problema, depois escreva o código",
        "Dica: otimização prematura é a raiz de todos os males — Knuth",
        "Dica: a melhor mensagem de erro é a que nunca aparece",
        "Dica: máquinas devem pensar, pessoas devem sonhar — HypeAI",
        nullptr, nullptr, nullptr, nullptr,
        "Avançar",
        "Voltar",
        "Concluir",
        "Pular",
        "Entrar",
        "Digitar PIN",
        "Reiniciar",
        "Desligar",
        nullptr,
    };

    const char* const* i18n_table_for(LangId id) noexcept {
        switch (id) {
            case LangId::Russian: return i18n_table_ru;
            case LangId::German: return i18n_table_de;
            case LangId::French: return i18n_table_fr;
            case LangId::Spanish: return i18n_table_es;
            case LangId::Portuguese: return i18n_table_pt;
            case LangId::English:
            default: return i18n_table_en;
        }
    }
}
