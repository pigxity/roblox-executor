const vscode = require('vscode');

const DESTINATION = "http://localhost:21523/run-file";

function activate(context) {
    const command = vscode.commands.registerCommand('sendCurrentFile.post', async () => {
        const editor = vscode.window.activeTextEditor;
        if (!editor) {
            return;
        }

        try {
            const response = await fetch(DESTINATION, {
                method: 'POST',
                headers: { 'Content-Type': 'text/plain; charset=utf-8' },
                body: editor.document.uri.fsPath,
            });

            if (!response.ok) {
                throw new Error(`HTTP ${response.status}: ${response.statusText}`);
            }

            vscode.window.showInformationMessage(`File sent to ${DESTINATION}`);
        } catch (error) {
            vscode.window.showErrorMessage(error.message);
        }
    });

    context.subscriptions.push(command);
}

function deactivate() {}

module.exports = {
    activate,
    deactivate
};