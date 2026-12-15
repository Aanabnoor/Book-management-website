#include <winsock2.h>
#include <iostream>
#include <fstream>
#include <string>
#include <sstream>
#include <cstdlib>
using namespace std;

const int MAX_BOOKS = 100;

struct Book {
    int id;
    string title;
    string author;
    string category;
    string shelf;
    string price_qty;
    string status;
};

Book books[MAX_BOOKS];
int bookCount = 0;

string intToStr(int num) {
    stringstream ss;
    ss << num;
    return ss.str();
}

string stripPipe(string text) {
    string clean = "";
    for (int i = 0; i < (int)text.length(); i++) {
        if (text[i] != '|') clean += text[i];
    }
    return clean;
}

string escapeHTML(string text) {
    string safe = "";
    for (int i = 0; i < (int)text.length(); i++) {
        if (text[i] == '&') safe += "&amp;";
        else if (text[i] == '<') safe += "&lt;";
        else if (text[i] == '>') safe += "&gt;";
        else if (text[i] == '"') safe += "&quot;";
        else safe += text[i];
    }
    return safe;
}

string toLowerStr(string text) {
    for (int i = 0; i < (int)text.length(); i++) {
        if (text[i] >= 'A' && text[i] <= 'Z') text[i] = text[i] + 32;
    }
    return text;
}

string urlDecode(string str) {
    string out = "";
    for (int i = 0; i < (int)str.length(); i++) {
        if (str[i] == '+') {
            out += ' ';
        } else if (str[i] == '%' && i + 2 < (int)str.length()) {
            string hex = str.substr(i + 1, 2);
            int val = 0;
            for (int j = 0; j < 2; j++) {
                val *= 16;
                char c = hex[j];
                if (c >= '0' && c <= '9') val += (c - '0');
                else if (c >= 'A' && c <= 'F') val += (c - 'A' + 10);
                else if (c >= 'a' && c <= 'f') val += (c - 'a' + 10);
            }
            out += (char)val;
            i += 2;
        } else {
            out += str[i];
        }
    }
    return out;
}

string getParam(string data, string key) {
    string searchKey = key + "=";
    size_t pos = 0;
    while (pos < data.length()) {
        size_t found = data.find(searchKey, pos);
        if (found == string::npos) return "";
        if (found == 0 || data[found - 1] == '&') {
            size_t start = found + searchKey.length();
            size_t end = data.find('&', start);
            string raw = (end == string::npos) ? data.substr(start) : data.substr(start, end - start);
            return urlDecode(raw);
        }
        pos = found + 1;
    }
    return "";
}

void saveBooks() {
    ofstream outFile("books.txt");
    for (int i = 0; i < bookCount; i++) {
        outFile << books[i].id << "|"
                << stripPipe(books[i].title) << "|"
                << stripPipe(books[i].author) << "|"
                << stripPipe(books[i].category) << "|"
                << stripPipe(books[i].shelf) << "|"
                << stripPipe(books[i].price_qty) << "|"
                << stripPipe(books[i].status) << "\n";
    }
    outFile.close();
}

void loadBooks() {
    bookCount = 0;
    ifstream inFile("books.txt");
    if (!inFile) {
        ofstream createFile("books.txt");
        createFile.close();
        return;
    }
    string line;
    while (getline(inFile, line) && bookCount < MAX_BOOKS) {
        if (line == "") continue;
        string parts[7];
        int partIdx = 0;
        string current = "";
        for (int i = 0; i < (int)line.length(); i++) {
            if (line[i] == '|' && partIdx < 6) {
                parts[partIdx++] = current;
                current = "";
            } else {
                current += line[i];
            }
        }
        parts[partIdx] = current;
        if (partIdx == 6) {
            int parsedId = atoi(parts[0].c_str());
            if (parsedId > 0) {
                books[bookCount].id = parsedId;
                books[bookCount].title = parts[1];
                books[bookCount].author = parts[2];
                books[bookCount].category = parts[3];
                books[bookCount].shelf = parts[4];
                books[bookCount].price_qty = parts[5];
                books[bookCount].status = parts[6];
                bookCount++;
            }
        }
    }
    inFile.close();
}

int findBook(int id) {
    for (int i = 0; i < bookCount; i++) {
        if (books[i].id == id) return i;
    }
    return -1;
}

int getNextID() {
    int maxID = 100;
    for (int i = 0; i < bookCount; i++) {
        if (books[i].id > maxID) maxID = books[i].id;
    }
    return maxID + 1;
}

void sortBooksAZ() {
    for (int i = 0; i < bookCount - 1; i++) {
        for (int j = 0; j < bookCount - i - 1; j++) {
            if (toLowerStr(books[j].title) > toLowerStr(books[j + 1].title)) {
                Book temp = books[j];
                books[j] = books[j + 1];
                books[j + 1] = temp;
            }
        }
    }
}

string renderPage(string query, string filterStatus, bool isSearch) {
    loadBooks();
    sortBooksAZ();

    ifstream htmlFile("index.html");
    if (!htmlFile) return "<h1>Error: index.html not found!</h1>";
    string html = "", line;
    while (getline(htmlFile, line)) html += line + "\n";
    htmlFile.close();

    string rows = "";
    string modalCards = "";
    string qLower = toLowerStr(query);
    int shown = 0;

    for (int i = 0; i < bookCount; i++) {
        if (filterStatus != "" && filterStatus != "All" && books[i].status != filterStatus) continue;
        if (qLower != "") {
            bool mTitle = toLowerStr(books[i].title).find(qLower) != string::npos;
            bool mAuthor = toLowerStr(books[i].author).find(qLower) != string::npos;
            bool mShelf = toLowerStr(books[i].shelf).find(qLower) != string::npos;
            if (!mTitle && !mAuthor && !mShelf) continue;
        }
        shown++;
        string badgeClass = "available";
        if (books[i].status == "Reserved") badgeClass = "reserved";
        else if (books[i].status == "Out of Stock") badgeClass = "out-of-stock";

        string selAvail = (books[i].status == "Available") ? "selected" : "";
        string selRes = (books[i].status == "Reserved") ? "selected" : "";
        string selOut = (books[i].status == "Out of Stock") ? "selected" : "";

        string idStr = intToStr(books[i].id);

        rows += "<tr><td>" + idStr + "</td>"
                "<td>" + escapeHTML(books[i].title) + "</td>"
                "<td>" + escapeHTML(books[i].author) + "</td>"
                "<td>" + escapeHTML(books[i].category) + "</td>"
                "<td>" + escapeHTML(books[i].shelf) + "</td>"
                "<td>" + escapeHTML(books[i].price_qty) + "</td>"
                "<td><span class='badge " + badgeClass + "'>" + escapeHTML(books[i].status) + "</span></td>"
                "<td><form action='/update' method='POST' class='inline-form'>"
                "<input type='hidden' name='id' value='" + idStr + "'>"
                "<input type='text' name='shelf' value='" + escapeHTML(books[i].shelf) + "' title='Shelf Code' required>"
                "<input type='text' name='price_qty' value='" + escapeHTML(books[i].price_qty) + "' title='Price / Qty' required>"
                "<select name='status'>"
                "<option value='Available' " + selAvail + ">Available</option>"
                "<option value='Reserved' " + selRes + ">Reserved</option>"
                "<option value='Out of Stock' " + selOut + ">Out of Stock</option>"
                "</select><button type='submit' class='btn btn-update'>Update<" "/button><" "/form></td>"
                "<td><form action='/delete' method='POST' class='inline-form'>"
                "<input type='hidden' name='id' value='" + idStr + "'>"
                "<button type='submit' class='btn btn-delete'>Delete<" "/button><" "/form></td></tr>\n";

        if (isSearch) {
            modalCards += "<div class='book-detail-item'>"
                          "<div class='detail-header'>"
                          "<div><h3>" + escapeHTML(books[i].title) + "</h3>"
                          "<p class='detail-price'>" + escapeHTML(books[i].price_qty) + "</p><" "/div>"
                          "<span class='badge " + badgeClass + "'>" + escapeHTML(books[i].status) + "</span>"
                          "<" "/div>"
                          "<div class='detail-grid'>"
                          "<div class='detail-row'><span>Book ID</span><strong>#" + idStr + "</strong><" "/div>"
                          "<div class='detail-row'><span>Author</span><strong>" + escapeHTML(books[i].author) + "</strong><" "/div>"
                          "<div class='detail-row'><span>Category</span><strong>" + escapeHTML(books[i].category) + "</strong><" "/div>"
                          "<div class='detail-row'><span>Shelf Location</span><strong>" + escapeHTML(books[i].shelf) + "</strong><" "/div>"
                          "<" "/div><" "/div>";
        }
    }

    if (shown == 0) {
        rows = "<tr><td colspan='9' style='text-align:center; padding:20px;'>No book record</td></tr>\n";
    }

    string marker = "<!-- C++_BOOK_ROWS_HERE -->";
    size_t pos = html.find(marker);
    if (pos != string::npos) html.replace(pos, marker.length(), rows);

       string modalHTML = "";
    if (isSearch && query != "" && shown > 0) 
 {
        modalHTML = "<div id='searchModal' class='modal-overlay'>"
                    "<div class='modal-card'>"
                    "<button type='button' id='closeModalX' class='modal-close'>&times;</button>"
                    "<div class='modal-left'>"
                    "<img src='readora.png' alt='Readora Book'>"
                    "<span class='modal-brand-tag'>READORA CATALOG</span>"
                    "</div>"
                    "<div class='modal-right'>"
                    + modalCards +
                    "<button type='button' id='closeModalBtn' class='btn btn-primary modal-done-btn'>Close Preview</button>"
                    "</div></div></div>";
    }

    string modalMarker = "REPLACE_MODAL_HERE";
    size_t mPos = html.find(modalMarker);
    if (mPos != string::npos) html.replace(mPos, modalMarker.length(), modalHTML);

    return html;
}

string readBinaryFile(string filename) {
ifstream f(filename.c_str(), ios::binary);
if (!f) return "";
stringstream buffer;
buffer << f.rdbuf();
f.close();
return buffer.str();
}
int main() {
loadBooks();
WSADATA wsa;
WSAStartup(MAKEWORD(2, 2), &wsa);
SOCKET serverSock = socket(AF_INET, SOCK_STREAM, 0);
sockaddr_in addr;
addr.sin_family = AF_INET;
addr.sin_addr.s_addr = INADDR_ANY;
addr.sin_port = htons(9090);
if (bind(serverSock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
cout << "Bind failed! Error: " << WSAGetLastError() << "\n";
system("pause");
return 1;
}
listen(serverSock, 10);
cout << "Readora Server Started! Open Chrome and visit: http://localhost:9090\n";
while (true) {
SOCKET clientSock = accept(serverSock, NULL, NULL);
if (clientSock == INVALID_SOCKET) continue;
string req = "";
char buf[4096];
int bytes;
size_t headerEnd = string::npos;
int contentLength = 0;
while ((bytes = recv(clientSock, buf, 4095, 0)) > 0) {
buf[bytes] = '\0';
req.append(buf, bytes);
if (headerEnd == string::npos) {
headerEnd = req.find("\r\n\r\n");
if (headerEnd != string::npos) {
string headersLower = toLowerStr(req.substr(0, headerEnd));
size_t clPos = headersLower.find("content-length:");
if (clPos != string::npos) {
size_t valStart = clPos + 15;
size_t valEnd = headersLower.find("\r\n", valStart);
contentLength = atoi(headersLower.substr(valStart, valEnd - valStart).c_str());
}
}
}
if (headerEnd != string::npos) {
int currentBodyLen = (int)req.size() - (int)(headerEnd + 4);
if (currentBodyLen >= contentLength) {
break;
}
}
}
if (req.empty()) {
closesocket(clientSock);
continue;
}
size_t sp1 = req.find(' ');
size_t sp2 = req.find(' ', sp1 + 1);
string method = req.substr(0, sp1);
string fullPath = req.substr(sp1 + 1, sp2 - sp1 - 1);
string path = fullPath, queryStr = "";
size_t qPos = fullPath.find('?');
if (qPos != string::npos) {
path = fullPath.substr(0, qPos);
queryStr = fullPath.substr(qPos + 1);
}
string body = "";
size_t bodyPos = req.find("\r\n\r\n");
if (bodyPos != string::npos) body = req.substr(bodyPos + 4);
string response = "";
if (path == "/style.css") {
string css = readBinaryFile("style.css");
response = "HTTP/1.1 200 OK\r\nContent-Type: text/css\r\nContent-Length: " + intToStr((int)css.size()) + "\r\n\r\n" + css;
} else if (path == "/readora.png") {
string img = readBinaryFile("readora.png");
response = "HTTP/1.1 200 OK\r\nContent-Type: image/png\r\nContent-Length: " + intToStr((int)img.size()) + "\r\n\r\n" + img;
} else if (method == "POST" && path == "/add") {
loadBooks();
if (bookCount < MAX_BOOKS) {
string t = getParam(body, "title");
string a = getParam(body, "author");
string s = getParam(body, "shelf");
if (t != "" && a != "" && s != "") {
books[bookCount].id = getNextID();
books[bookCount].title = t;
books[bookCount].author = a;
books[bookCount].category = getParam(body, "category");
books[bookCount].shelf = s;
books[bookCount].price_qty = getParam(body, "price_qty");
books[bookCount].status = getParam(body, "status");
bookCount++;
saveBooks();
}
}
response = "HTTP/1.1 303 See Other\r\nLocation: /\r\nContent-Length: 0\r\n\r\n";
} else if (method == "POST" && path == "/update") {
loadBooks();
int id = atoi(getParam(body, "id").c_str());
int idx = findBook(id);
if (idx != -1) {
string s = getParam(body, "shelf");
string pq = getParam(body, "price_qty");
string st = getParam(body, "status");
if (s != "") books[idx].shelf = s;
if (pq != "") books[idx].price_qty = pq;
if (st != "") books[idx].status = st;
saveBooks();
}
response = "HTTP/1.1 303 See Other\r\nLocation: /\r\nContent-Length: 0\r\n\r\n";
} else if (method == "POST" && path == "/delete") {
loadBooks();
int id = atoi(getParam(body, "id").c_str());
int idx = findBook(id);
if (idx != -1) {
for (int i = idx; i < bookCount - 1; i++) books[i] = books[i + 1];
bookCount--;
saveBooks();
}
response = "HTTP/1.1 303 See Other\r\nLocation: /\r\nContent-Length: 0\r\n\r\n";
} else if (path == "/search") {
string page = renderPage(getParam(queryStr, "query"), getParam(queryStr, "filter_status"), true);
response = "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nContent-Length: " + intToStr((int)page.size()) + "\r\n\r\n" + page;
} else {
string page = renderPage("", "All", false);
response = "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nContent-Length: " + intToStr((int)page.size()) + "\r\n\r\n" + page;
}
send(clientSock, response.c_str(), (int)response.size(), 0);
closesocket(clientSock);
}
WSACleanup();
return 0;
}
