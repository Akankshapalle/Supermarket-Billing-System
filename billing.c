/*
 * Supermarket Billing System (C)
 * Compile: gcc supermarket_billing.c -o billing
 * Run    : ./billing        (Windows: billing.exe)
 */

#include <stdio.h>
#include <string.h>
#include <time.h>

#define MAX_PRODUCTS 8
#define MAX_CART 50
#define GST_RATE 0.05
#define DISCOUNT_THRESHOLD 1000.0
#define DISCOUNT_RATE 0.10

typedef struct {
    int id;
    char name[30];
    float price;
    int stock;
} Product;

typedef struct {
    int index;   /* index into products[] */
    int qty;
} CartItem;

Product products[MAX_PRODUCTS] = {
    {101, "Rice (1 kg)",        60.0f, 100},
    {102, "Wheat Flour (1 kg)", 45.0f,  80},
    {103, "Sugar (1 kg)",       42.0f,  90},
    {104, "Milk (1 L)",         56.0f,  50},
    {105, "Eggs (dozen)",       84.0f,  40},
    {106, "Cooking Oil (1 L)", 150.0f,  60},
    {107, "Biscuits",           20.0f, 200},
    {108, "Soap",               38.0f, 120}
};

CartItem cart[MAX_CART];
int cartCount = 0;

/* Safely read an integer from the user */
int readInt(const char *prompt, int *value) {
    char buf[50];
    printf("%s", prompt);
    if (fgets(buf, sizeof(buf), stdin) == NULL) return 0;
    return sscanf(buf, "%d", value) == 1;
}

int findProduct(int id) {
    for (int i = 0; i < MAX_PRODUCTS; i++)
        if (products[i].id == id) return i;
    return -1;
}

int findInCart(int index) {
    for (int i = 0; i < cartCount; i++)
        if (cart[i].index == index) return i;
    return -1;
}

void showProducts(void) {
    printf("\n====================================================\n");
    printf("%-6s%-24s%10s%10s\n", "ID", "Product", "Price(Rs)", "Stock");
    printf("====================================================\n");
    for (int i = 0; i < MAX_PRODUCTS; i++)
        printf("%-6d%-24s%10.2f%10d\n", products[i].id, products[i].name,
               products[i].price, products[i].stock);
    printf("====================================================\n");
}

void addToCart(void) {
    int id, qty;
    if (!readInt("Enter product ID: ", &id)) { printf("Invalid input.\n"); return; }

    int p = findProduct(id);
    if (p == -1) { printf("Invalid product ID.\n"); return; }

    if (!readInt("Enter quantity: ", &qty) || qty <= 0) {
        printf("Quantity must be a positive number.\n");
        return;
    }

    int c = findInCart(p);
    int already = (c == -1) ? 0 : cart[c].qty;
    if (qty + already > products[p].stock) {
        printf("Not enough stock. Available: %d\n", products[p].stock - already);
        return;
    }

    if (c == -1) {
        if (cartCount >= MAX_CART) { printf("Cart is full.\n"); return; }
        cart[cartCount].index = p;
        cart[cartCount].qty = qty;
        cartCount++;
    } else {
        cart[c].qty += qty;
    }
    printf("Added %d x %s\n", qty, products[p].name);
}

void removeFromCart(void) {
    int id;
    if (!readInt("Enter product ID to remove: ", &id)) { printf("Invalid input.\n"); return; }

    int p = findProduct(id);
    int c = (p == -1) ? -1 : findInCart(p);
    if (c == -1) { printf("Item not in cart.\n"); return; }

    for (int i = c; i < cartCount - 1; i++) cart[i] = cart[i + 1];
    cartCount--;
    printf("Item removed.\n");
}

void showCart(void) {
    if (cartCount == 0) { printf("\nCart is empty.\n"); return; }
    printf("\n--- Your Cart ---\n");
    for (int i = 0; i < cartCount; i++) {
        Product *p = &products[cart[i].index];
        printf("%-24s %3d x %7.2f = %9.2f\n", p->name, cart[i].qty,
               p->price, cart[i].qty * p->price);
    }
}

/* Prints the bill to any stream (screen or file) */
void printBill(FILE *out, const char *customer, const char *timeStr,
               float subtotal, float discount, float gst, float total) {
    fprintf(out, "========================================================\n");
    fprintf(out, "                  SUPERMARKET BILL\n");
    fprintf(out, "========================================================\n");
    fprintf(out, "Customer : %s\n", customer);
    fprintf(out, "Date     : %s\n", timeStr);
    fprintf(out, "--------------------------------------------------------\n");
    fprintf(out, "%-24s%5s%10s%12s\n", "Item", "Qty", "Rate", "Amount");
    fprintf(out, "--------------------------------------------------------\n");
    for (int i = 0; i < cartCount; i++) {
        Product *p = &products[cart[i].index];
        fprintf(out, "%-24s%5d%10.2f%12.2f\n", p->name, cart[i].qty,
                p->price, cart[i].qty * p->price);
    }
    fprintf(out, "--------------------------------------------------------\n");
    fprintf(out, "%-44s%12.2f\n", "Subtotal", subtotal);
    fprintf(out, "%-44s%12.2f\n", "Discount (10% above Rs 1000)", -discount);
    fprintf(out, "%-44s%12.2f\n", "GST (5%)", gst);
    fprintf(out, "========================================================\n");
    fprintf(out, "%-44s%12.2f\n", "TOTAL", total);
    fprintf(out, "========================================================\n");
    fprintf(out, "        Thank you for shopping with us!\n");
}

int generateBill(const char *customer) {
    if (cartCount == 0) { printf("\nCart is empty. Nothing to bill.\n"); return 0; }

    float subtotal = 0;
    for (int i = 0; i < cartCount; i++)
        subtotal += cart[i].qty * products[cart[i].index].price;

    float discount = (subtotal > DISCOUNT_THRESHOLD) ? subtotal * DISCOUNT_RATE : 0;
    float gst = (subtotal - discount) * GST_RATE;
    float total = subtotal - discount + gst;

    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    char timeStr[30], fileName[50];
    strftime(timeStr, sizeof(timeStr), "%d-%m-%Y %H:%M:%S", t);
    strftime(fileName, sizeof(fileName), "bill_%Y%m%d_%H%M%S.txt", t);

    printf("\n");
    printBill(stdout, customer, timeStr, subtotal, discount, gst, total);

    FILE *fp = fopen(fileName, "w");
    if (fp != NULL) {
        printBill(fp, customer, timeStr, subtotal, discount, gst, total);
        fclose(fp);
        printf("\nBill saved as %s\n", fileName);
    } else {
        printf("\nCould not save bill to file.\n");
    }

    /* Reduce stock */
    for (int i = 0; i < cartCount; i++)
        products[cart[i].index].stock -= cart[i].qty;

    cartCount = 0;
    return 1;
}

void readName(char *name, int size) {
    printf("Enter customer name: ");
    if (fgets(name, size, stdin) == NULL) { strcpy(name, "Guest"); return; }
    name[strcspn(name, "\n")] = '\0';
    if (name[0] == '\0') strcpy(name, "Guest");
}

int main(void) {
    char customer[50];
    int choice;

    printf("Welcome to the Supermarket Billing System\n");
    readName(customer, sizeof(customer));

    while (1) {
        printf("\n1. View Products\n2. Add Item to Cart\n3. Remove Item from Cart\n");
        printf("4. View Cart\n5. Generate Bill\n6. Exit\n");

        if (!readInt("Choose an option (1-6): ", &choice)) {
            printf("Invalid choice. Try again.\n");
            continue;
        }

        switch (choice) {
            case 1: showProducts(); break;
            case 2: showProducts(); addToCart(); break;
            case 3: removeFromCart(); break;
            case 4: showCart(); break;
            case 5:
                if (generateBill(customer)) {
                    char buf[10];
                    printf("\nStart a new customer? (y/n): ");
                    if (fgets(buf, sizeof(buf), stdin) && (buf[0] == 'y' || buf[0] == 'Y'))
                        readName(customer, sizeof(customer));
                    else {
                        printf("Goodbye!\n");
                        return 0;
                    }
                }
                break;
            case 6: printf("Goodbye!\n"); return 0;
            default: printf("Invalid choice. Try again.\n");
        }
    }
}