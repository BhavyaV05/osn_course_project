#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "../include/file_manager.h"

#define TEST_STORAGE_PATH "./test_storage"

void test_file_creation() {
    printf("Testing file creation...\n");
    
    file_manager_t* fm = file_manager_create(TEST_STORAGE_PATH);
    assert(fm != NULL);
    
    // Test creating a new file
    int result = file_manager_create_file(fm, "test1.txt", "user1");
    assert(result == SUCCESS);
    
    // Test creating duplicate file
    result = file_manager_create_file(fm, "test1.txt", "user2");
    assert(result == ERROR_FILE_EXISTS);
    
    // Test creating another file
    result = file_manager_create_file(fm, "test2.txt", "user1");
    assert(result == SUCCESS);
    
    file_manager_destroy(fm);
    printf("File creation tests passed!\n");
}

void test_file_read_write() {
    printf("Testing file read/write...\n");
    
    file_manager_t* fm = file_manager_create(TEST_STORAGE_PATH);
    assert(fm != NULL);
    
    // Create a file
    file_manager_create_file(fm, "read_test.txt", "user1");
    
    // Test reading empty file
    char content[MAX_CONTENT_LEN];
    int result = file_manager_read_file(fm, "read_test.txt", content, sizeof(content));
    assert(result == SUCCESS);
    assert(strlen(content) == 0);
    
    // Test reading non-existent file
    result = file_manager_read_file(fm, "nonexistent.txt", content, sizeof(content));
    assert(result == ERROR_FILE_NOT_FOUND);
    
    file_manager_destroy(fm);
    printf("File read/write tests passed!\n");
}

void test_sentence_operations() {
    printf("Testing sentence operations...\n");
    
    file_manager_t* fm = file_manager_create(TEST_STORAGE_PATH);
    assert(fm != NULL);
    
    // Create a file with some content
    file_manager_create_file(fm, "sentence_test.txt", "user1");
    
    // Test writing to sentence
    int result = file_manager_write_begin(fm, "sentence_test.txt", 0);
    assert(result == SUCCESS);
    
    result = file_manager_write_execute(fm, "sentence_test.txt", 0, 0, "Hello");
    assert(result == SUCCESS);
    
    result = file_manager_write_execute(fm, "sentence_test.txt", 0, 1, "world!");
    assert(result == SUCCESS);
    
    result = file_manager_write_end(fm, "sentence_test.txt", 0);
    assert(result == SUCCESS);
    
    // Read and verify content
    char content[MAX_CONTENT_LEN];
    file_manager_read_file(fm, "sentence_test.txt", content, sizeof(content));
    printf("Content: %s\n", content);
    assert(strstr(content, "Hello") != NULL);
    assert(strstr(content, "world!") != NULL);
    
    file_manager_destroy(fm);
    printf("Sentence operations tests passed!\n");
}

void test_undo_functionality() {
    printf("Testing undo functionality...\n");
    
    file_manager_t* fm = file_manager_create(TEST_STORAGE_PATH);
    assert(fm != NULL);
    
    file_manager_create_file(fm, "undo_test.txt", "user1");
    
    // Write initial content
    file_manager_write_begin(fm, "undo_test.txt", 0);
    file_manager_write_execute(fm, "undo_test.txt", 0, 0, "Initial");
    file_manager_write_end(fm, "undo_test.txt", 0);
    
    char content1[MAX_CONTENT_LEN];
    file_manager_read_file(fm, "undo_test.txt", content1, sizeof(content1));
    
    // Make a change
    file_manager_write_begin(fm, "undo_test.txt", 0);
    file_manager_write_execute(fm, "undo_test.txt", 0, 0, "Modified");
    file_manager_write_end(fm, "undo_test.txt", 0);
    
    char content2[MAX_CONTENT_LEN];
    file_manager_read_file(fm, "undo_test.txt", content2, sizeof(content2));
    assert(strcmp(content1, content2) != 0);
    
    // Undo the change
    int result = file_manager_undo_change(fm, "undo_test.txt");
    assert(result == SUCCESS);
    
    char content3[MAX_CONTENT_LEN];
    file_manager_read_file(fm, "undo_test.txt", content3, sizeof(content3));
    assert(strcmp(content1, content3) == 0);
    
    file_manager_destroy(fm);
    printf("Undo functionality tests passed!\n");
}

void test_access_control() {
    printf("Testing access control...\n");
    
    file_manager_t* fm = file_manager_create(TEST_STORAGE_PATH);
    assert(fm != NULL);
    
    file_manager_create_file(fm, "access_test.txt", "owner");
    
    // Test owner has access
    assert(file_manager_has_read_access(fm, "access_test.txt", "owner") == 1);
    assert(file_manager_has_write_access(fm, "access_test.txt", "owner") == 1);
    
    // Test other user has no access initially
    assert(file_manager_has_read_access(fm, "access_test.txt", "user2") == 0);
    assert(file_manager_has_write_access(fm, "access_test.txt", "user2") == 0);
    
    // Add read access for user2
    int result = file_manager_add_access(fm, "access_test.txt", "user2", 1, 0);
    assert(result == SUCCESS);
    
    assert(file_manager_has_read_access(fm, "access_test.txt", "user2") == 1);
    assert(file_manager_has_write_access(fm, "access_test.txt", "user2") == 0);
    
    // Add write access for user2
    result = file_manager_add_access(fm, "access_test.txt", "user2", 1, 1);
    assert(result == SUCCESS);
    
    assert(file_manager_has_write_access(fm, "access_test.txt", "user2") == 1);
    
    // Remove access
    result = file_manager_remove_access(fm, "access_test.txt", "user2");
    assert(result == SUCCESS);
    
    assert(file_manager_has_read_access(fm, "access_test.txt", "user2") == 0);
    
    file_manager_destroy(fm);
    printf("Access control tests passed!\n");
}

void test_file_deletion() {
    printf("Testing file deletion...\n");
    
    file_manager_t* fm = file_manager_create(TEST_STORAGE_PATH);
    assert(fm != NULL);
    
    file_manager_create_file(fm, "delete_test.txt", "user1");
    
    // Verify file exists
    char content[MAX_CONTENT_LEN];
    int result = file_manager_read_file(fm, "delete_test.txt", content, sizeof(content));
    assert(result == SUCCESS);
    
    // Delete file
    result = file_manager_delete_file(fm, "delete_test.txt");
    assert(result == SUCCESS);
    
    // Verify file doesn't exist
    result = file_manager_read_file(fm, "delete_test.txt", content, sizeof(content));
    assert(result == ERROR_FILE_NOT_FOUND);
    
    // Try to delete non-existent file
    result = file_manager_delete_file(fm, "nonexistent.txt");
    assert(result == ERROR_FILE_NOT_FOUND);
    
    file_manager_destroy(fm);
    printf("File deletion tests passed!\n");
}

void test_file_info() {
    printf("Testing file info...\n");
    
    file_manager_t* fm = file_manager_create(TEST_STORAGE_PATH);
    assert(fm != NULL);
    
    file_manager_create_file(fm, "info_test.txt", "user1");
    
    // Write some content to get stats
    file_manager_write_begin(fm, "info_test.txt", 0);
    file_manager_write_execute(fm, "info_test.txt", 0, 0, "This");
    file_manager_write_execute(fm, "info_test.txt", 0, 1, "is");
    file_manager_write_execute(fm, "info_test.txt", 0, 2, "a");
    file_manager_write_execute(fm, "info_test.txt", 0, 3, "test.");
    file_manager_write_end(fm, "info_test.txt", 0);
    
    file_metadata_t info;
    int result = file_manager_get_info(fm, "info_test.txt", &info);
    assert(result == SUCCESS);
    
    assert(strcmp(info.filename, "info_test.txt") == 0);
    assert(strcmp(info.owner, "user1") == 0);
    assert(info.word_count > 0);
    assert(info.char_count > 0);
    assert(info.sentence_count > 0);
    
    printf("File info: words=%d, chars=%d, sentences=%d\n", 
           info.word_count, info.char_count, info.sentence_count);
    
    file_manager_destroy(fm);
    printf("File info tests passed!\n");
}

void run_all_tests() {
    printf("Starting comprehensive file manager tests...\n\n");
    
    // Clean up test directory first
    system("rm -rf " TEST_STORAGE_PATH);
    
    test_file_creation();
    test_file_read_write();
    test_sentence_operations();
    test_undo_functionality();
    test_access_control();
    test_file_deletion();
    test_file_info();
    
    printf("\nAll tests passed! ✓\n");
    
    // Clean up
    system("rm -rf " TEST_STORAGE_PATH);
}

int main() {
    run_all_tests();
    return 0;
}