#include <iostream>
#include <string>

#include "EncoderDecoder.h"
#include "ExtraMenu.h"
#include "InputUtils.h"
#include "Performance.h"

using std::cin;
using std::cout;
using std::string;

static void showMenu()
{
    cout << "\n";
    cout << "============================================\n";
    cout << "   BST SYMBOL ENCODER AND DECODER\n";
    cout << "============================================\n";
    cout << "1. Insert Symbol Mapping\n";
    cout << "2. Display All Mappings\n";
    cout << "3. Search Mapping\n";
    cout << "4. Encode Message\n";
    cout << "5. Decode Message\n";
    cout << "6. Delete Mapping\n";
    cout << "7. Display BST Traversals\n";
    cout << "8. Performance Analysis\n";
    cout << "9. Advanced Features\n";
    cout << "0. Exit\n";
    cout << "============================================\n";
}

int main()
{
    EncoderDecoder app;

    Session session;
    int choice;
    string message;
    string result;
    char original;
    char encoded;

    do
    {
        showMenu();
        choice = readChoice();

        if (!cin) break;
        const string before = app.exportText();

        switch (choice)
        {
            case 1:
                if (readCharacter("Enter original character: ", original) &&
                    readCharacter("Enter encoded symbol: ", encoded))
                {
                    app.addMapping(original, encoded);
                }
                break;

            case 2:
                app.displayMappings();
                break;

            case 3:
                if (readCharacter("Enter character to search: ", original))
                {
                    app.searchMapping(original);
                }
                break;

            case 4:
                cout << "Enter original message: ";
                std::getline(cin, message);

                if (message.empty())
                {
                    cout << "Message cannot be empty!\n";
                    break;
                }

                if (app.encodeMessage(message, result))
                {
                    session.history.add(message, result);
                    cout << "Encoded message: " << result << std::endl;
                }
                break;

            case 5:
                cout << "Enter encoded message: ";
                std::getline(cin, message);

                if (message.empty())
                {
                    cout << "Message cannot be empty!\n";
                    break;
                }

                if (app.decodeMessage(message, result))
                {
                    session.history.addDecoded(message, result);
                    cout << "Decoded message: " << result << std::endl;
                }
                break;

            case 6:
                if (readCharacter("Enter original character to delete: ", original))
                {
                    app.deleteMapping(original);
                }
                break;

            case 7:
                app.displayTraversals();
                break;

            case 8:
                performanceAnalysis();
                break;

            case 9:
                extraMenu(app, session);
                break;

            case 0:
                cout << "Thank you for using the application!\n";
                break;

            default:
                cout << "Invalid menu choice! Try again.\n";
        }
        if (choice == 1 || choice == 6) session.undo.record(before, app);
    }
    while (choice != 0);

    return 0;
}
