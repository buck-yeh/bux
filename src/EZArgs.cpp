#include "EZArgs.h"
#include <cstring>      // strchr()
#include <filesystem>   // std::filesystem::path
#include <format>       // std::format()

namespace bux {

//
//      Implement Classes
//
std::string C_ErrorOrIndex::message() const
{
    return m_optIndex? std::format("argv[{}]: {}",*m_optIndex,m_message): m_message;
}

C_EZArgs::C_FlagDef &C_EZArgs::create_flag_def(std::string_view name, char short_name, std::string_view description)
/*! \param [in] name Long flag name, with or without -- prefix
    \param [in] short_name Short flag name as a single letter
    \param [in] description Decribe the flag
    \exception std::runtime_error if \c name is prefixed with a single '-' letter
    \return The created flag struct
*/
{
    if (name.starts_with("--"))
        name.remove_prefix(2);
    else if (name.starts_with('-'))
        throw std::runtime_error{"Invalid flag name: " + std::string{name}};

    auto &dst = m_flags.emplace_back();
    dst.m_name          = name;
    dst.m_descOneLiner  = description;
    dst.m_shortName     = short_name;
    return dst;
}

std::string C_EZArgs::retro_path(const char *const argv[]) const
{
    std::vector<const char*> polish_args;
    for (auto cur = this; cur; cur = cur->m_owner)
        polish_args.emplace_back(*(argv--));

    std::string ret;
    for (auto i = polish_args.rbegin(); i != polish_args.rend(); ++i)
    {
        if (ret.empty())
            ret = std::filesystem::path{*i}.filename().string();
        else
        {
            ret += ' ';
            ret += *i;
        }
    }
    return ret;
}

C_ErrorOrIndex C_EZArgs::help_full(const char *const argv[]) const
{
    // Synthesize USAGE
    std::string help = "USAGE: " + retro_path(argv);
    std::string validActions;
    switch (m_up2u.index())
    {
    case UP2U_NULL:
        break;
    case UP2U_LAYOUT:
        {
            auto &lo = std::get<UP2U_LAYOUT>(m_up2u);
            const auto minPosArgs = lo.m_posCounts.empty()? lo.m_posArgs.size(): lo.m_posCounts.front();
            for (size_t i = 0; i < minPosArgs; ++i)
                ((help += " <") += lo.m_posArgs[i]) += '>';

            std::string optionals;
            if (lo.m_unlimited)
                optionals = "...";

            size_t ub = lo.m_posArgs.size();
            for (auto i: lo.m_posCounts)
            {
                std::string t;
                for (auto j = i; j < ub; ++j)
                    t += (t.empty()? "[<": "> <") + lo.m_posArgs[j];

                if (!t.empty())
                {
                    if (optionals.empty())
                        optionals = t + ">]";
                    else
                        optionals = t + "> " + optionals + ']';
                }
                ub = i;
            }
            if (!optionals.empty())
                (help += ' ') += optionals;
        }
        break;
    case UP2U_SUBCMD:
        validActions += "VALID ACTIONS:\n";
        {
            auto &subcmds = std::get<UP2U_SUBCMD>(m_up2u);
            std::string actions;
            size_t positionalCount{};
            for (auto &i: subcmds)
            {
                actions += actions.empty()? '(': '|';
                actions += i.first;
                ((validActions += "  ") += i.first) += '\n';
                if (!i.second.m_desc.empty())
                    ((validActions += '\t') += i.second.m_desc) += '\n';
                if (i.second.m_up2u.index() != UP2U_NULL)
                    ++positionalCount;
            }
            (help += ' ') += actions;
            if (!positionalCount)
                help += ')';
            else if (positionalCount < subcmds.size())
                help += ") [...]";
            else
                help += ") ...";
        }
    }

    for (auto cur = this; cur; cur = cur->m_owner)
        for (auto &def: cur->m_flags)
        {
            help += " [-";
            if (def.m_shortName)
                help += def.m_shortName;
            else
                (help += '-') += def.m_name;

            if (def.m_parse)
                help += def.m_trigger? " [ARG]": " ARG";

            help += ']';
        }
    if (!hShielded())
        help += " [-h]";
    else if (!helpShielded())
        help += " [--help]";

    help += '\n';

    // Append DESCRIPTION if any
    if (!m_desc.empty())
    {
        help += "\n"
                "DESCRIPTION:\n"
                "  ";
        help += m_desc;
    }
    if (help.back() != '\n')
        help += '\n';

    // '\n'-ended guaranteed
    if (!validActions.empty())
        help += validActions;
    else
    {
        // Append flag helps if any
        std::string flags = help_flags();
        const char *help_flag{};
        switch ((hShielded()?0:2) + (helpShielded()?0:1))
        {
        case 1:
            help_flag = "  --help\n";
            break;
        case 2:
            help_flag = "  -h\n";
            break;
        case 3:
            help_flag = "  -h, --help\n";
            break;
        }
        if (help_flag)
            flags.append(help_flag).append("\tDisplay this help and exit\n");
        if (!flags.empty())
            help += "\n"
                    "VALID FLAGS:\n" + flags;

        flags.clear();
        for (auto cur = m_owner; cur; cur = cur->m_owner)
            flags += cur->help_flags();
        if (!flags.empty())
            help += "\n"
                    "INHERITED FLAGS:\n" + flags;
    }

    // '\n'-ended guaranteed
    if (!m_details.empty())
    {
        help += "\n"
                "DETAILED:\n"
                "  ";
        help += m_details;
        if (m_details.back() != '\n')
            help += '\n';
    }

    // '\n'-ended guaranteed
    return help;
}

std::string C_EZArgs::help_flags() const
{
    std::string help;
    for (auto &def: m_flags)
    {
        help += "  -";
        if (def.m_shortName)
        {
            help += def.m_shortName;
            if (!def.m_name.empty())
                (help += ", --") += def.m_name;
        }
        else
            (help += '-') += def.m_name;

        if (def.m_parse)
            help += def.m_trigger? " [ARG]": " ARG";

        help += '\n';
        if (!def.m_descOneLiner.empty())
            (help += '\t').append(def.m_descOneLiner) += '\n';
    }
    return help;
}

std::string C_EZArgs::help_tip(const std::string &error, const char *const argv[]) const
{
    const char *helpFlag{};
    if (!hShielded())
        helpFlag = "-h";
    else if (!helpShielded())
        helpFlag = "--help";

    if (helpFlag)
        return std::format("{}\nType \"{} {}\" to read the help", error, retro_path(argv), helpFlag);

    return error;
}

C_ErrorOrIndex C_EZArgs::parseArgs(size_t argc, const char *const argv[]) const
/*! The body of parse(), which see
*/
{
    size_t ind = 1;
    const auto help_requested = [this](std::string_view arg) {
        // Either builtin help flag is off once a user-defined flag takes its name
        return (arg == "-h" && !hShielded()) || (arg == "--help" && !helpShielded());
    };
    switch (m_up2u.index())
    {
    case UP2U_NULL: // trivial case
        break;
    case UP2U_LAYOUT: // with positional arguments
        for (; ind < argc && argv[ind][0] != '-'; ++ind);
        m_totoalPositionArgs = ind;
        if (ind < argc && help_requested(argv[ind]))
            return help_full(argv);
        else
        {
            auto &lo = std::get<UP2U_LAYOUT>(m_up2u);
            size_t lower_bound = 0;
            for (auto i: lo.m_posCounts)
            {
                if (lower_bound < ind && ind <= i)
                {
                    std::string message;
                    if (!lower_bound)
                    {
                        const bool plural = i > 1;
                        message = "Positional argument";
                        if (plural)
                            message += 's';
                        for (size_t j = 0; j < i; ++j)
                            message.append(" <").append(lo.m_posArgs[j]) += '>';

                        message += plural? " are required":  " is required";
                    }
                    else
                        message = std::to_string(ind-1).append(ind > 2? " positonal arguments are":  " positonal argument is").append(" not allowed");

                    return {help_tip(message,argv), ind};
                }
                lower_bound = i + 1;
            }
            if (!lo.m_unlimited && ind > lo.m_posArgs.size() + 1)
            {
                std::string message = "Too many positional arguments:";
                for (auto &i: lo.m_posArgs)
                    message.append(" <").append(i) += '>';
                return {help_tip(message,argv), ind};
            }
        }
        break;
    case UP2U_SUBCMD: // into subcommands
        if (ind >= argc || help_requested(argv[ind]))
            return help_full(argv);
        else
        {
            for (auto &i: std::get<UP2U_SUBCMD>(m_up2u))
                if (i.first == argv[ind])
                {
                    auto ret = i.second.parseArgs(argc-ind, argv+ind);
                    if (ret)
                    {
                        m_totoalPositionArgs = i.second.m_totoalPositionArgs + ind;
                        return ret.m_optIndex.value() + ind;
                    }
                    return ret;
                }

            return {help_tip(std::string("Unknown subcommand: ")+argv[ind], argv), ind};
        }
    }
    const auto flagStartInd = ind;

    // Parse un-ordered flags
    for (; ind < argc; ++ind)
    {
        auto arg = argv[ind];
        if (arg[0] != '-')
            // Not flag initial
            return {help_tip(std::string("Unexpected argument: ")+arg, argv), ind};

        const auto followed_by_value = [&] { return ind+1 < argc && !is_valid_flag(&argv[ind+1], int(argc-(ind+1))); };
        if (arg[1] == '-')
            // Match full flag name
        {
            const std::string_view flag{arg + 2};
            const auto eqpos = flag.find('=');
            const auto flag_name = flag.substr(0, eqpos);
            const auto def = find_longname_def(flag_name);
            if (!def)
            {
                if ("help" == flag_name)
                    return help_full(argv);

                return {help_tip(std::string("Unknown flag: --")+=flag_name, argv), ind};
            }
            const bool eq_connected = eqpos != flag.npos;
            if (eq_connected || followed_by_value())
                // Flag with value
            {
                if (!def->m_parse)
                    return {help_tip(std::string("Value parser absent: ")+arg, argv), ind};

                def->m_parse(eq_connected? flag.substr(eqpos+1): argv[++ind]);
            }
            else if (def->m_trigger)
                // Flag without value
                def->m_trigger();
            else
                return {help_tip(std::string(def->m_parse?"Missing flag value: ":"Triggerless flag: ")+arg, argv), ind};

            continue;
        }

        // Match continous short flag names
        while (const char sname = *++arg)
        {
            const auto def = find_shortname_def(sname);
            if (!def)
            {
                if ('h' == sname)
                    return help_full(argv);

                return {help_tip(std::string("Unknown flag: -")+=sname, argv), ind};
            }
            if (!arg[1] && followed_by_value())
                // Flag with value
            {
                if (!def->m_parse)
                    return {help_tip(std::string("Value parser absent: -")+sname, argv), ind};

                def->m_parse(argv[++ind]);
            }
            else if (def->m_trigger)
                // Flag without value
                def->m_trigger();
            else
                return {help_tip(std::string(def->m_parse?"Missing flag value: -":"Triggerless flag: -")+sname, argv), ind};
        }
    } // for (; ind < argc; ++ind)

    if (m_onParsed)
        m_onParsed();

    return flagStartInd;
}

const C_EZArgs::C_FlagDef* C_EZArgs::find_shortname_def(char sname) const
{
    for (auto cur = this; cur; cur = cur->m_owner)
        for (auto& def : cur->m_flags)
        {
            if (def.m_shortName == sname)
                // Matched
                return &def;
        }
    return nullptr;
}

const C_EZArgs::C_FlagDef* C_EZArgs::find_longname_def(std::string_view name) const
{
    for (auto cur = this; cur; cur = cur->m_owner)
        for (auto& def : cur->m_flags)
        {
            if (def.m_name == name)
                // Matched
                return &def;
        }
    return nullptr;
}

bool C_EZArgs::helpShielded() const
{
    return nullptr != find_longname_def("help");
}

bool C_EZArgs::hShielded() const
{
    return nullptr != find_shortname_def('h');
}

bool C_EZArgs::is_valid_flag(const char *const *argv_rest, int argc_rest) const
{
    const auto arg = *argv_rest;
    if (*arg != '-')
        return false;

    if (arg[1] == '-')
        // Match full flag name
    {
        const auto flag = arg + 2;
        const auto eqsign = strchr(flag, '=');
        const auto flag_name = eqsign ? std::string_view(flag, size_t(eqsign - flag)) : std::string_view(flag);
        return nullptr != find_longname_def(flag_name);
    }

    // Match every short flag
    for (auto p = arg; *++p;)
        if (auto const def = find_shortname_def(*p))
        {
            if (p[1])
            {
                if (!def->m_trigger)
                    return false;
            }
            else
            {
                if (def->m_trigger)
                    return true;

                // (def->m_parse != nullptr) implied
                if (argc_rest < 2 || is_valid_flag(argv_rest+1, argc_rest-1))
                    return false;
            }
        }
        else
            return false;

    return true;
}

} //namespace bux
